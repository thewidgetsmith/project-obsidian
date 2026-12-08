/**
 * @file test_uart_if.cpp
 * @brief Tests for the UART link transport (design D1).
 *
 * Runs against the mock HAL: frames are injected with `uart_inject_rx` and
 * sent frames are captured with `uart_tx_data`. Every test calls
 * `uart_if_init()` first because the module state is file-static and survives
 * between tests.
 */
#include <string.h>

#include "protocol.h"
#include "test_mock_hal.h"
#include "uart_if.h"
#include "unity.h"

using namespace obsidian;

// ─── Tests ───

void test_uart_if_init_opens_link_uart() {
    TEST_ASSERT_TRUE(uart_if_init());
    TEST_ASSERT_EQUAL_UINT32(115200, hal::mock::uart_baud());
    TEST_ASSERT_EQUAL_UINT16(0, uart_if_error_count());
}

void test_uart_if_receive_frame() {
    uart_if_init();

    static const uint8_t payload[8] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire =
        protocol_build_frame(PROTOCOL_CMD_DRIVE, payload, sizeof(payload), frame, sizeof(frame));
    hal::mock::uart_inject_rx(frame, wire);

    uart_frame_t rx;
    TEST_ASSERT_TRUE(uart_if_receive(&rx));
    TEST_ASSERT_EQUAL_UINT8(PROTOCOL_CMD_DRIVE, rx.cmd);
    TEST_ASSERT_EQUAL_UINT8(sizeof(payload), rx.len);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(payload, rx.payload, sizeof(payload));
    TEST_ASSERT_EQUAL_UINT16(0, uart_if_error_count());

    // Nothing else is waiting, so the next call reports no frame.
    TEST_ASSERT_FALSE(uart_if_receive(&rx));
}

void test_uart_if_two_frames_one_read() {
    uart_if_init();

    static const uint8_t payload_a[2] = {0x0A, 0x0B};
    static const uint8_t payload_b[3] = {0x11, 0x22, 0x33};
    uint8_t batch[2 * PROTOCOL_MAX_FRAME];
    const size_t wire_a = protocol_build_frame(PROTOCOL_CMD_HELLO, payload_a, sizeof(payload_a),
                                               batch, sizeof(batch));
    const size_t wire_b = protocol_build_frame(PROTOCOL_CMD_STOP, payload_b, sizeof(payload_b),
                                               batch + wire_a, sizeof(batch) - wire_a);
    hal::mock::uart_inject_rx(batch, wire_a + wire_b);

    uart_frame_t rx;
    TEST_ASSERT_TRUE(uart_if_receive(&rx));
    TEST_ASSERT_EQUAL_UINT8(PROTOCOL_CMD_HELLO, rx.cmd);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(payload_a, rx.payload, sizeof(payload_a));

    TEST_ASSERT_TRUE(uart_if_receive(&rx));
    TEST_ASSERT_EQUAL_UINT8(PROTOCOL_CMD_STOP, rx.cmd);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(payload_b, rx.payload, sizeof(payload_b));

    TEST_ASSERT_FALSE(uart_if_receive(&rx));
    TEST_ASSERT_EQUAL_UINT16(0, uart_if_error_count());
}

void test_uart_if_interbyte_timeout() {
    uart_if_init();
    hal::mock::set_now_ms(0);

    static const uint8_t payload[8] = {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire =
        protocol_build_frame(PROTOCOL_CMD_DRIVE, payload, sizeof(payload), frame, sizeof(frame));

    // Half a frame at t = 0, then nothing for longer than the inter-byte timeout.
    hal::mock::uart_inject_rx(frame, 4);
    uart_frame_t rx;
    TEST_ASSERT_FALSE(uart_if_receive(&rx));
    TEST_ASSERT_EQUAL_UINT16(0, uart_if_error_count());

    hal::mock::set_now_ms(10);
    TEST_ASSERT_FALSE(uart_if_receive(&rx));
    TEST_ASSERT_EQUAL_UINT16(1, uart_if_error_count());

    // The discarded partial frame does not desynchronise the parser.
    hal::mock::uart_inject_rx(frame, wire);
    TEST_ASSERT_TRUE(uart_if_receive(&rx));
    TEST_ASSERT_EQUAL_UINT8(PROTOCOL_CMD_DRIVE, rx.cmd);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(payload, rx.payload, sizeof(payload));
    TEST_ASSERT_EQUAL_UINT16(1, uart_if_error_count());
}

void test_uart_if_send_builds_frame() {
    uart_if_init();
    hal::mock::uart_tx_clear();

    static const uint8_t payload[2] = {PROTOCOL_STATUS_OK, 0x00};
    TEST_ASSERT_TRUE(uart_if_send(PROTOCOL_CMD_HELLO_ACK, payload, sizeof(payload)));

    uint8_t expected[PROTOCOL_MAX_FRAME];
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_HELLO_ACK, payload, sizeof(payload),
                                             expected, sizeof(expected));
    TEST_ASSERT_EQUAL_UINT(wire, hal::mock::uart_tx_len());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, hal::mock::uart_tx_data(), wire);

    // A payload longer than PROTOCOL_MAX_PAYLOAD cannot be built.
    static const uint8_t too_long[PROTOCOL_MAX_PAYLOAD + 1] = {0};
    TEST_ASSERT_FALSE(uart_if_send(PROTOCOL_CMD_DRIVE, too_long, sizeof(too_long)));
    TEST_ASSERT_EQUAL_UINT(wire, hal::mock::uart_tx_len());
}
