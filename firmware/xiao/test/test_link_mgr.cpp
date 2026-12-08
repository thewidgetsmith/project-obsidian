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