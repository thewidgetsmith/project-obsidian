/**
 * @file test_web_ctl.cpp
 * @brief Tests for the web control state (design D3, task 2.1).
 *
 * Runs against the mock HAL. Every test calls `link_mgr_init()` and
 * `web_ctl_init()` first because the module state is file-static and
 * survives between tests.
 */
#include <stdio.h>
#include <string.h>

#include "hal/hal.h"
#include "link_mgr.h"
#include "protocol.h"
#include "test_mock_hal.h"
#include "unity.h"
#include "web_ctl.h"

using namespace obsidian;

// ─── Helpers ───

/**
 * @brief Count the frames with one command in the TX capture, decode the last
 *        DRIVE payload and clear the capture.
 * @param cmd        Command ID to count.
 * @param last_drive Destination for the last DRIVE payload, or NULL.
 * @return Number of frames whose CMD is `cmd`.
 */
// NOLINTNEXTLINE(readability-avoid-unneeded-internal-declaration)
__attribute__((unused)) static uint16_t take_tx_frames(uint8_t cmd, protocol_drive_t* last_drive) {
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

/**
 * @brief Inject a TELEMETRY frame and poll the link manager so the link comes
 *        up.
 */
__attribute__((unused)) static void bring_link_up() {
    protocol_telemetry_t t = {11800, 1500, 0x00};
    uint8_t payload[PROTOCOL_LEN_TELEMETRY];
    protocol_encode_telemetry(&t, payload);
    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t wire = protocol_build_frame(PROTOCOL_CMD_TELEMETRY, payload,
                                             PROTOCOL_LEN_TELEMETRY, frame, sizeof(frame));
    hal::mock::uart_inject_rx(frame, wire);
    link_mgr_poll();
}

// ─── Tests ───

void test_web_ctl_first_client_gets_slot() {
    link_mgr_init();
    web_ctl_init();

    TEST_ASSERT_TRUE(web_ctl_on_open(5, 0));
    TEST_ASSERT_EQUAL_INT(5, web_ctl_controller_fd());
}

void test_web_ctl_second_client_refused() {
    link_mgr_init();
    web_ctl_init();

    TEST_ASSERT_TRUE(web_ctl_on_open(5, 0));
    TEST_ASSERT_FALSE(web_ctl_on_open(6, 0));
    TEST_ASSERT_EQUAL_INT(5, web_ctl_controller_fd());
}

void test_web_ctl_slot_freed_on_close() {
    link_mgr_init();
    web_ctl_init();

    TEST_ASSERT_TRUE(web_ctl_on_open(5, 0));
    web_ctl_on_close(5);
    TEST_ASSERT_EQUAL_INT(-1, web_ctl_controller_fd());
    TEST_ASSERT_TRUE(web_ctl_on_open(6, 0));
    TEST_ASSERT_EQUAL_INT(6, web_ctl_controller_fd());
}

void test_web_ctl_frames_from_others_ignored() {
    link_mgr_init();
    web_ctl_init();

    TEST_ASSERT_TRUE(web_ctl_on_open(5, 0));
    web_ctl_on_frame(6, "L 1", strlen("L 1"), 0);
    web_ctl_on_frame(6, "x", strlen("x"), 0);
    TEST_ASSERT_EQUAL_UINT16(0, web_ctl_unknown_count());
    TEST_ASSERT_EQUAL_UINT16(0, web_ctl_bad_count());
}

void test_web_ctl_counts_unknown_and_bad() {
    link_mgr_init();
    web_ctl_init();

    TEST_ASSERT_TRUE(web_ctl_on_open(5, 0));
    web_ctl_on_frame(5, "L 1", strlen("L 1"), 0);
    web_ctl_on_frame(5, "D 1", strlen("D 1"), 0);
    TEST_ASSERT_EQUAL_UINT16(1, web_ctl_unknown_count());
    TEST_ASSERT_EQUAL_UINT16(1, web_ctl_bad_count());
}

void test_web_ctl_callbacks_quiet() {
    link_mgr_init();
    web_ctl_init();

    web_ctl_on_open(5, 0);
    web_ctl_on_frame(5, "D 300 0 0 0", strlen("D 300 0 0 0"), 0);
    web_ctl_on_close(5);

    TEST_ASSERT_EQUAL_UINT(0, static_cast<unsigned>(hal::mock::log_len()));
    TEST_ASSERT_EQUAL_UINT(0, static_cast<unsigned>(hal::mock::uart_tx_len()));
}

void test_web_ctl_callbacks_use_critical_section() {
    link_mgr_init();
    web_ctl_init();

    const uint32_t before = hal::mock::critical_enter_count();
    web_ctl_on_open(5, 0);
    web_ctl_on_frame(5, "D 300 0 0 0", strlen("D 300 0 0 0"), 0);

    TEST_ASSERT_TRUE(hal::mock::critical_enter_count() >= before + 2);
    TEST_ASSERT_EQUAL_UINT16(0, hal::mock::critical_depth());
}