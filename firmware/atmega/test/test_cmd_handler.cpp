/**
 * @file test_cmd_handler.cpp
 * @brief Tests for the command handler (design D2).
 *
 * Runs against the mock HAL: frames are injected with `uart_inject_rx` and
 * replies are captured with `uart_tx_data`. Every test calls
 * `cmd_handler_init()` first because the module state is file-static and
 * survives between tests.
 */
#include <string.h>

#include "cmd_handler.h"
#include "protocol.h"
#include "test_mock_hal.h"
#include "unity.h"

using namespace obsidian;

// ─── Helpers ───

static void inject_frame(uint8_t cmd, const uint8_t* payload, uint8_t len) {
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire = protocol_build_frame(cmd, payload, len, frame, sizeof(frame));
    TEST_ASSERT_NOT_EQUAL(0U, wire);
    hal::mock::uart_inject_rx(frame, wire);
}

static void expect_ack(uint8_t cmd, uint8_t status) {
    uint8_t expected[PROTOCOL_MAX_FRAME];
    const uint8_t payload[PROTOCOL_LEN_ACK] = {cmd, status};
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_ACK, payload, sizeof(payload), expected,
                                             sizeof(expected));
    TEST_ASSERT_EQUAL_UINT(wire, hal::mock::uart_tx_len());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, hal::mock::uart_tx_data(), wire);
}

// ─── Tests ───

void test_cmd_handler_starts_timed_out(void) {
    cmd_handler_init();
    TEST_ASSERT_TRUE(cmd_handler_is_timed_out());

    protocol_drive_t drive;
    cmd_handler_get_drive(&drive);
    TEST_ASSERT_EQUAL_INT16(0, drive.thrust);
    TEST_ASSERT_EQUAL_INT16(0, drive.strafe);
    TEST_ASSERT_EQUAL_INT16(0, drive.yaw);
    TEST_ASSERT_EQUAL_INT16(0, drive.gimbal);
}

void test_cmd_handler_drive_stored_and_acked(void) {
    cmd_handler_init();
    hal::mock::set_now_ms(10);
    hal::mock::uart_tx_clear();

    const protocol_drive_t in = {500, -250, 100, 750};
    uint8_t payload[PROTOCOL_LEN_DRIVE];
    protocol_encode_drive(&in, payload);
    inject_frame(PROTOCOL_CMD_DRIVE, payload, sizeof(payload));

    cmd_handler_poll();
    expect_ack(PROTOCOL_CMD_DRIVE, PROTOCOL_STATUS_OK);

    protocol_drive_t out;
    cmd_handler_get_drive(&out);
    TEST_ASSERT_EQUAL_INT16(500, out.thrust);
    TEST_ASSERT_EQUAL_INT16(-250, out.strafe);
    TEST_ASSERT_EQUAL_INT16(100, out.yaw);
    TEST_ASSERT_EQUAL_INT16(750, out.gimbal);
    TEST_ASSERT_FALSE(cmd_handler_is_timed_out());
}

void test_cmd_handler_drive_range_error_keeps_previous(void) {
    cmd_handler_init();
    hal::mock::uart_tx_clear();

    // Store a valid drive first.
    const protocol_drive_t first = {500, 0, 0, 0};
    uint8_t payload[PROTOCOL_LEN_DRIVE];
    protocol_encode_drive(&first, payload);
    inject_frame(PROTOCOL_CMD_DRIVE, payload, sizeof(payload));
    cmd_handler_poll();
    hal::mock::uart_tx_clear();

    // Out of range: rejected, previous drive kept.
    const protocol_drive_t bad = {1001, 0, 0, 0};
    protocol_encode_drive(&bad, payload);
    inject_frame(PROTOCOL_CMD_DRIVE, payload, sizeof(payload));
    cmd_handler_poll();
    expect_ack(PROTOCOL_CMD_DRIVE, PROTOCOL_STATUS_RANGE_ERROR);

    protocol_drive_t out;
    cmd_handler_get_drive(&out);
    TEST_ASSERT_EQUAL_INT16(500, out.thrust);
    TEST_ASSERT_EQUAL_INT16(0, out.strafe);
    TEST_ASSERT_EQUAL_INT16(0, out.yaw);
    TEST_ASSERT_EQUAL_INT16(0, out.gimbal);
}

void test_cmd_handler_wrong_len_range_error(void) {
    cmd_handler_init();
    hal::mock::uart_tx_clear();

    // A valid drive first, so "unchanged" is observable.
    const protocol_drive_t stored = {500, 0, 0, 0};
    uint8_t payload[PROTOCOL_LEN_DRIVE];
    protocol_encode_drive(&stored, payload);
    inject_frame(PROTOCOL_CMD_DRIVE, payload, sizeof(payload));
    cmd_handler_poll();
    hal::mock::uart_tx_clear();

    // DRIVE with the wrong LEN: range error, drive unchanged.
    const uint8_t short_payload[PROTOCOL_LEN_DRIVE - 2] = {0};
    inject_frame(PROTOCOL_CMD_DRIVE, short_payload, sizeof(short_payload));
    cmd_handler_poll();
    expect_ack(PROTOCOL_CMD_DRIVE, PROTOCOL_STATUS_RANGE_ERROR);

    protocol_drive_t out;
    cmd_handler_get_drive(&out);
    TEST_ASSERT_EQUAL_INT16(500, out.thrust);
    TEST_ASSERT_EQUAL_INT16(0, out.strafe);
    TEST_ASSERT_EQUAL_INT16(0, out.yaw);
    TEST_ASSERT_EQUAL_INT16(0, out.gimbal);
}

void test_cmd_handler_unknown_command(void) {
    cmd_handler_init();
    hal::mock::uart_tx_clear();

    inject_frame(0x10, NULL, 0);
    cmd_handler_poll();
    expect_ack(0x10, PROTOCOL_STATUS_UNKNOWN_COMMAND);
}

void test_cmd_handler_reserved_id_unknown(void) {
    cmd_handler_init();
    hal::mock::uart_tx_clear();

    inject_frame(0x03, NULL, 0);
    cmd_handler_poll();
    expect_ack(0x03, PROTOCOL_STATUS_UNKNOWN_COMMAND);
}

void test_cmd_handler_stop_zeroes(void) {
    cmd_handler_init();
    hal::mock::uart_tx_clear();

    // Store a drive, then STOP.
    const protocol_drive_t in = {500, -250, 100, 750};
    uint8_t payload[PROTOCOL_LEN_DRIVE];
    protocol_encode_drive(&in, payload);
    inject_frame(PROTOCOL_CMD_DRIVE, payload, sizeof(payload));
    cmd_handler_poll();
    hal::mock::uart_tx_clear();

    inject_frame(PROTOCOL_CMD_STOP, NULL, 0);
    cmd_handler_poll();
    expect_ack(PROTOCOL_CMD_STOP, PROTOCOL_STATUS_OK);

    protocol_drive_t out;
    cmd_handler_get_drive(&out);
    TEST_ASSERT_EQUAL_INT16(0, out.thrust);
    TEST_ASSERT_EQUAL_INT16(0, out.strafe);
    TEST_ASSERT_EQUAL_INT16(0, out.yaw);
    TEST_ASSERT_EQUAL_INT16(0, out.gimbal);
    TEST_ASSERT_FALSE(cmd_handler_is_timed_out());
}

void test_cmd_handler_hello_ack_ok(void) {
    cmd_handler_init();
    hal::mock::uart_tx_clear();

    const uint8_t payload[PROTOCOL_LEN_HELLO] = {PROTOCOL_VERSION};
    inject_frame(PROTOCOL_CMD_HELLO, payload, sizeof(payload));
    cmd_handler_poll();

    uint8_t expected[PROTOCOL_MAX_FRAME];
    const uint8_t ack_payload[PROTOCOL_LEN_HELLO_ACK] = {PROTOCOL_VERSION, PROTOCOL_STATUS_OK};
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_HELLO_ACK, ack_payload,
                                             sizeof(ack_payload), expected, sizeof(expected));
    TEST_ASSERT_EQUAL_UINT(wire, hal::mock::uart_tx_len());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, hal::mock::uart_tx_data(), wire);
}

void test_cmd_handler_hello_ack_mismatch(void) {
    cmd_handler_init();
    hal::mock::uart_tx_clear();

    const uint8_t payload[PROTOCOL_LEN_HELLO] = {0x02};
    inject_frame(PROTOCOL_CMD_HELLO, payload, sizeof(payload));
    cmd_handler_poll();

    uint8_t expected[PROTOCOL_MAX_FRAME];
    const uint8_t ack_payload[PROTOCOL_LEN_HELLO_ACK] = {PROTOCOL_VERSION,
                                                         PROTOCOL_STATUS_VERSION_MISMATCH};
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_HELLO_ACK, ack_payload,
                                             sizeof(ack_payload), expected, sizeof(expected));
    TEST_ASSERT_EQUAL_UINT(wire, hal::mock::uart_tx_len());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, hal::mock::uart_tx_data(), wire);
}

void test_cmd_handler_gimbal_angle(void) {
    TEST_ASSERT_EQUAL_UINT8(0, cmd_handler_gimbal_angle(-1000));
    TEST_ASSERT_EQUAL_UINT8(90, cmd_handler_gimbal_angle(0));
    TEST_ASSERT_EQUAL_UINT8(180, cmd_handler_gimbal_angle(1000));
}
