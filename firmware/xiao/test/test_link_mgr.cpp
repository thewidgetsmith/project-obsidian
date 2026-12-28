/**
 * @file test_link_mgr.cpp
 * @brief Tests for the link manager (design D2, task 2.1).
 *
 * Runs against the mock HAL: sent frames are captured with `uart_tx_data`.
 * Every test calls `link_mgr_init()` first because the module state is
 * file-static and survives between tests. Tests that poll over a long span
 * call `take_tx_frames` after every poll so the 256-byte TX buffer never
 * fills.
 */
#include <stdio.h>
#include <string.h>

#include "hal/hal.h"
#include "link_mgr.h"
#include "protocol.h"
#include "test_mock_hal.h"
#include "unity.h"

using namespace obsidian;

// ─── Helpers ───

/**
 * @brief Count the frames with one command in the TX capture, decode the last
 *        DRIVE payload and clear the capture.
 * @param cmd        Command ID to count.
 * @param last_drive Destination for the last DRIVE payload, or NULL.
 * @return Number of frames whose CMD is `cmd`.
 */
static uint16_t take_tx_frames(uint8_t cmd, protocol_drive_t* last_drive) {
    protocol_parser_t parser;
    protocol_parser_init(&parser);

    uint16_t count = 0;
    const uint8_t* tx = hal::mock::uart_tx_data();
    const size_t tx_len = hal::mock::uart_tx_len();
    for (size_t i = 0; i < tx_len; i++) {
        const protocol_parse_result_t result = protocol_parse_byte(&parser, tx[i]);
        if (result == PROTOCOL_PARSE_FRAME_READY) {
            if (protocol_frame_cmd(&parser) != cmd) {
                continue;
            }
            count++;
            if (last_drive != nullptr && protocol_frame_cmd(&parser) == PROTOCOL_CMD_DRIVE &&
                protocol_frame_len(&parser) == PROTOCOL_LEN_DRIVE) {
                protocol_decode_drive(protocol_frame_payload(&parser), last_drive);
            }
        }
    }

    hal::mock::uart_tx_clear();
    return count;
}

// ─── Tests ───

void test_link_mgr_hello_on_first_poll() {
    TEST_ASSERT_TRUE(link_mgr_init());
    hal::mock::set_now_ms(0);
    hal::mock::uart_tx_clear();

    link_mgr_poll();

    // One HELLO {PROTOCOL_VERSION} then one all-zero DRIVE. The TX capture
    // holds both frames; check the HELLO wire bytes at the start first,
    // before take_tx_frames clears the capture.
    static const uint8_t hello_payload[PROTOCOL_LEN_HELLO] = {PROTOCOL_VERSION};
    uint8_t expected_hello[PROTOCOL_MAX_FRAME];
    const size_t hello_wire =
        protocol_build_frame(PROTOCOL_CMD_HELLO, hello_payload, sizeof(hello_payload),
                             expected_hello, sizeof(expected_hello));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected_hello, hal::mock::uart_tx_data(), hello_wire);

    protocol_drive_t drive = {1, 1, 1, 1};
    TEST_ASSERT_EQUAL_UINT16(1, take_tx_frames(PROTOCOL_CMD_DRIVE, &drive));
    TEST_ASSERT_EQUAL_INT16(0, drive.thrust);
    TEST_ASSERT_EQUAL_INT16(0, drive.strafe);
    TEST_ASSERT_EQUAL_INT16(0, drive.yaw);
    TEST_ASSERT_EQUAL_INT16(0, drive.gimbal);
    hal::mock::uart_tx_clear();
}

void test_link_mgr_hello_retry_1hz() {
    link_mgr_init();

    uint16_t hellos = 0;
    for (uint32_t t = 0; t <= 2499; t++) {
        hal::mock::set_now_ms(t);
        link_mgr_poll();
        hellos += take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
        take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
    }
    // t = 0, 1000, 2000 → three HELLO frames.
    TEST_ASSERT_EQUAL_UINT16(3, hellos);
}

void test_link_mgr_drive_tick_10ms() {
    link_mgr_init();

    uint16_t drives = 0;
    for (uint32_t t = 0; t <= 99; t++) {
        hal::mock::set_now_ms(t);
        link_mgr_poll();
        // Count DRIVE frames first, then clear (HELLO is also sent but we
        // don't need it here; take_tx_frames clears the whole buffer).
        drives += take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
    }
    // t = 0, 10, …, 90 → ten DRIVE frames.
    TEST_ASSERT_EQUAL_UINT16(10, drives);
}

void test_link_mgr_drive_clamping() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    hal::mock::uart_tx_clear();

    link_mgr_set_drive(5000, -5000, 7, 0);
    link_mgr_poll();

    protocol_drive_t drive = {1, 1, 1, 1};
    TEST_ASSERT_EQUAL_UINT16(1, take_tx_frames(PROTOCOL_CMD_DRIVE, &drive));
    TEST_ASSERT_EQUAL_INT16(1000, drive.thrust);
    TEST_ASSERT_EQUAL_INT16(-1000, drive.strafe);
    TEST_ASSERT_EQUAL_INT16(7, drive.yaw);
    TEST_ASSERT_EQUAL_INT16(0, drive.gimbal);
}

void test_link_mgr_send_stop() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    hal::mock::uart_tx_clear();

    link_mgr_set_drive(100, 0, 0, 0);
    link_mgr_poll();
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);

    link_mgr_send_stop();
    TEST_ASSERT_EQUAL_UINT16(1, take_tx_frames(PROTOCOL_CMD_STOP, NULL));

    // The stored drive was zeroed: the next tick sends all zeros.
    hal::mock::set_now_ms(10);
    link_mgr_poll();
    protocol_drive_t drive = {1, 1, 1, 1};
    TEST_ASSERT_EQUAL_UINT16(1, take_tx_frames(PROTOCOL_CMD_DRIVE, &drive));
    TEST_ASSERT_EQUAL_INT16(0, drive.thrust);
    TEST_ASSERT_EQUAL_INT16(0, drive.strafe);
    TEST_ASSERT_EQUAL_INT16(0, drive.yaw);
    TEST_ASSERT_EQUAL_INT16(0, drive.gimbal);
}

void test_link_mgr_poll_does_not_block() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    // No RX bytes are waiting: poll must return without blocking.
    link_mgr_poll();
    TEST_ASSERT_EQUAL_UINT32(0, hal::now_ms());
}

// ─── Task 2.2 tests ───

/**
 * @brief Build a TELEMETRY frame with the given values and inject it.
 * @param voltage_mv Battery voltage in millivolts.
 * @param current_ma Battery current in milliamps.
 * @param flags      Status flags.
 */
static void inject_telemetry(uint16_t voltage_mv, int16_t current_ma, uint8_t flags) {
    protocol_telemetry_t t = {voltage_mv, current_ma, flags};
    uint8_t payload[PROTOCOL_LEN_TELEMETRY];
    protocol_encode_telemetry(&t, payload);
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_TELEMETRY, payload,
                                             PROTOCOL_LEN_TELEMETRY, frame, sizeof(frame));
    hal::mock::uart_inject_rx(frame, wire);
}

void test_link_mgr_up_on_uplink_frame() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    inject_telemetry(11800, 1500, 0x00);
    link_mgr_poll();

    TEST_ASSERT_TRUE(link_mgr_is_up());
    // The log must contain "link up\n".
    const char* log = (const char*)hal::mock::log_data();
    TEST_ASSERT_NOT_NULL(strstr(log, "link up\n"));
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}

void test_link_mgr_down_after_watchdog() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    inject_telemetry(11800, 1500, 0x00);
    link_mgr_poll();
    TEST_ASSERT_TRUE(link_mgr_is_up());
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);

    // t = 499: still within the 500 ms watchdog.
    hal::mock::set_now_ms(499);
    link_mgr_poll();
    TEST_ASSERT_TRUE(link_mgr_is_up());
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);

    // t = 500: watchdog expired.
    hal::mock::set_now_ms(500);
    link_mgr_poll();
    TEST_ASSERT_FALSE(link_mgr_is_up());
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}

void test_link_mgr_battery_stored() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    inject_telemetry(11800, 1500, 0x01);
    link_mgr_poll();

    link_battery_t battery;
    TEST_ASSERT_TRUE(link_mgr_get_battery(&battery));
    TEST_ASSERT_EQUAL_UINT16(11800, battery.voltage_mv);
    TEST_ASSERT_EQUAL_INT16(1500, battery.current_ma);
    TEST_ASSERT_EQUAL_UINT8(0x01, battery.flags);
    TEST_ASSERT_FALSE(battery.stale);
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}

void test_link_mgr_battery_stale_when_down() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    inject_telemetry(11800, 1500, 0x01);
    link_mgr_poll();
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);

    // Watchdog expires at t = 500.
    hal::mock::set_now_ms(500);
    link_mgr_poll();

    link_battery_t battery;
    TEST_ASSERT_TRUE(link_mgr_get_battery(&battery));
    TEST_ASSERT_EQUAL_UINT16(11800, battery.voltage_mv);
    TEST_ASSERT_EQUAL_INT16(1500, battery.current_ma);
    TEST_ASSERT_EQUAL_UINT8(0x01, battery.flags);
    TEST_ASSERT_TRUE(battery.stale);
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}

void test_link_mgr_version_mismatch_keeps_down() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    // Inject HELLO_ACK {0x02, 0x04} — status VERSION_MISMATCH.
    static const uint8_t hello_ack_payload[PROTOCOL_LEN_HELLO_ACK] = {0x02, 0x04};
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_HELLO_ACK, hello_ack_payload,
                                             PROTOCOL_LEN_HELLO_ACK, frame, sizeof(frame));
    hal::mock::uart_inject_rx(frame, wire);
    link_mgr_poll();
    TEST_ASSERT_FALSE(link_mgr_is_up());
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);

    // Even a valid TELEMETRY frame cannot bring the link up while mismatched.
    inject_telemetry(11800, 1500, 0x00);
    hal::mock::set_now_ms(10);
    link_mgr_poll();
    TEST_ASSERT_FALSE(link_mgr_is_up());
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}

// ─── Task 2.3 tests ───

void test_link_mgr_telemetry_log_1hz() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    for (uint32_t t = 0; t <= 900; t += 100) {
        hal::mock::set_now_ms(t);
        inject_telemetry(11800, -1500, 0x03);
        link_mgr_poll();
        take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
        take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
    }

    // t = 1000 with no new frame: the log line is emitted exactly once.
    hal::mock::set_now_ms(1000);
    link_mgr_poll();
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);

    const char* log = (const char*)hal::mock::log_data();
    TEST_ASSERT_NOT_NULL(strstr(log, "telemetry 10 11800 -1500 0x00000003\n"));
    // Exactly one occurrence.
    size_t count = 0;
    const char* p = log;
    while ((p = strstr(p, "telemetry 10 11800 -1500 0x00000003\n")) != NULL) {
        count++;
        p += 1;
    }
    TEST_ASSERT_EQUAL_UINT(1, count);
}

// ─── Task 1.2 tests ───

void test_link_mgr_state_no_reply_at_boot() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    link_mgr_poll();

    link_state_t state;
    link_mgr_get_state(&state);
    TEST_ASSERT_FALSE(state.up);
    TEST_ASSERT_EQUAL_UINT8(LINK_REASON_NO_REPLY, state.reason);
    TEST_ASSERT_FALSE(state.ever_rx);
    TEST_ASSERT_EQUAL_UINT32(0, state.ms_since_uplink);
    TEST_ASSERT_EQUAL_UINT8(0, state.peer_version);
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}

void test_link_mgr_state_up() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    inject_telemetry(11800, 1500, 0x00);
    link_mgr_poll();
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);

    hal::mock::set_now_ms(100);
    link_mgr_poll();

    link_state_t state;
    link_mgr_get_state(&state);
    TEST_ASSERT_TRUE(state.up);
    TEST_ASSERT_EQUAL_UINT8(LINK_REASON_NONE, state.reason);
    TEST_ASSERT_TRUE(state.ever_rx);
    TEST_ASSERT_EQUAL_UINT32(100, state.ms_since_uplink);
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}

void test_link_mgr_state_silent_after_watchdog() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    inject_telemetry(11800, 1500, 0x00);
    link_mgr_poll();
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);

    hal::mock::set_now_ms(1520);
    link_mgr_poll();

    link_state_t state;
    link_mgr_get_state(&state);
    TEST_ASSERT_FALSE(state.up);
    TEST_ASSERT_EQUAL_UINT8(LINK_REASON_NO_REPLY, state.reason);
    TEST_ASSERT_TRUE(state.ever_rx);
    TEST_ASSERT_EQUAL_UINT32(1520, state.ms_since_uplink);
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}

void test_link_mgr_state_version_mismatch() {
    link_mgr_init();
    hal::mock::set_now_ms(0);

    // Inject HELLO_ACK {0x02, PROTOCOL_STATUS_VERSION_MISMATCH}.
    static const uint8_t hello_ack_payload[PROTOCOL_LEN_HELLO_ACK] = {
        0x02, PROTOCOL_STATUS_VERSION_MISMATCH};
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_HELLO_ACK, hello_ack_payload,
                                             PROTOCOL_LEN_HELLO_ACK, frame, sizeof(frame));
    hal::mock::uart_inject_rx(frame, wire);
    link_mgr_poll();

    link_state_t state;
    link_mgr_get_state(&state);
    TEST_ASSERT_FALSE(state.up);
    TEST_ASSERT_EQUAL_UINT8(LINK_REASON_VERSION_MISMATCH, state.reason);
    TEST_ASSERT_EQUAL_UINT8(2, state.peer_version);
    take_tx_frames(PROTOCOL_CMD_HELLO, NULL);
    take_tx_frames(PROTOCOL_CMD_DRIVE, NULL);
}
