/**
 * @file test_web_server.cpp
 * @brief Tests for the web server module (design D5, task 3.2).
 *
 * Runs against the mock HAL and the network mock. Every test calls
 * `link_mgr_init()` before `web_server_init()` because the module state is
 * file-static and survives between tests.
 */
#include <cstring>

#include "hal/hal.h"
#include "link_mgr.h"
#include "protocol.h"
#include "test_mock_hal.h"
#include "test_mock_net.h"
#include "unity.h"
#include "web_ctl.h"
#include "web_server.h"

using namespace obsidian;

// ─── Helpers ───

/**
 * @brief Inject a TELEMETRY frame into the mock RX buffer.
 * @param mv    Battery voltage in millivolts.
 * @param ma    Battery current in milliamps.
 * @param flags Status flags (PROTOCOL_FLAG_*).
 */
static void inject_telemetry(uint16_t mv, int16_t ma, uint8_t flags) {
    protocol_telemetry_t t = {mv, ma, flags};
    uint8_t payload[PROTOCOL_LEN_TELEMETRY];
    protocol_encode_telemetry(&t, payload);

    uint8_t frame[PROTOCOL_MAX_FRAME];
    const size_t len = protocol_build_frame(PROTOCOL_CMD_TELEMETRY, payload, PROTOCOL_LEN_TELEMETRY,
                                            frame, sizeof(frame));
    hal::mock::uart_inject_rx(frame, len);
}

// ─── Tests ───

void test_web_server_init_starts_http() {
    hal::mock::log_clear();
    TEST_ASSERT_TRUE(web_server_init());

    TEST_ASSERT_EQUAL_UINT(1, static_cast<int>(mock_net::web_start_calls()));
    TEST_ASSERT_EQUAL_UINT(80, static_cast<int>(mock_net::last_web_port()));

    static const char expected[] = "web: http server on port 80\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(hal::mock::log_len()));
}

void test_web_server_init_fail() {
    mock_net::set_web_start_ok(false);
    hal::mock::log_clear();

    TEST_ASSERT_FALSE(web_server_init());

    static const char expected[] = "web: http server failed\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(hal::mock::log_len()));
}

void test_web_server_status_before_link() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    web_server_init();

    char buf[192];
    const size_t n = web_server_status_json(false, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(140, n);
    TEST_ASSERT_EQUAL_STRING(
        "{\"v\":1,\"link\":false,\"mv\":null,\"ma\":null,\"flags\":null,\"ctl\":false,"
        "\"err\":\"link_down\",\"err_detail\":\"no reply from motor controller since boot\"}",
        buf);
}

void test_web_server_snapshot_every_100ms() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    web_server_init();

    inject_telemetry(7412, 350, 0);
    link_mgr_poll();

    hal::mock::set_now_ms(99);
    web_server_poll();
    char buf[192];
    web_server_status_json(false, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"link\":false"));

    hal::mock::set_now_ms(100);
    web_server_poll();
    web_server_status_json(false, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING(
        "{\"v\":1,\"link\":true,\"mv\":7412,\"ma\":350,\"flags\":0,\"ctl\":false,\"err\":\"\","
        "\"err_detail\":\"\"}",
        buf);
}

void test_web_server_status_uses_critical_section() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    web_server_init();

    const uint32_t before = hal::mock::critical_enter_count();
    char buf[192];
    web_server_status_json(false, buf, sizeof(buf));

    TEST_ASSERT_EQUAL_UINT32(before + 1, hal::mock::critical_enter_count());
    TEST_ASSERT_EQUAL_UINT16(0, hal::mock::critical_depth());
}

void test_web_server_status_ctl_flag() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    web_server_init();

    char buf[192];
    web_server_status_json(true, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"ctl\":true"));
}

// ─── Task 3.2 tests ───

void test_web_server_pushes_status_to_controller() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    web_server_init();
    web_ctl_on_open(7, 0);

    hal::mock::set_now_ms(499);
    web_server_poll();
    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(mock_net::ws_send_calls()));

    hal::mock::set_now_ms(500);
    web_server_poll();
    TEST_ASSERT_EQUAL_UINT(1, static_cast<int>(mock_net::ws_send_calls()));
    TEST_ASSERT_EQUAL_INT(7, mock_net::last_ws_fd());
    TEST_ASSERT_NOT_NULL(strstr(mock_net::last_ws_text(), "\"ctl\":true"));
}

void test_web_server_no_push_without_controller() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    web_server_init();

    hal::mock::set_now_ms(500);
    web_server_poll();
    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(mock_net::ws_send_calls()));
}

void test_web_server_poll_runs_control() {
    link_mgr_init();
    hal::mock::set_now_ms(0);
    web_server_init();
    web_ctl_on_open(7, 0);
    web_ctl_on_close(7);

    hal::mock::set_now_ms(10);
    web_server_poll();

    const char* log = reinterpret_cast<const char*>(hal::mock::log_data());
    TEST_ASSERT_NOT_NULL(strstr(log, "web: controller disconnected\n"));

    // Check that a STOP frame was written to the UART
    protocol_parser_t parser;
    protocol_parser_init(&parser);
    uint16_t stop_count = 0;
    const uint8_t* tx = hal::mock::uart_tx_data();
    const size_t tx_len = hal::mock::uart_tx_len();
    for (size_t i = 0; i < tx_len; i++) {
        const protocol_parse_result_t result = protocol_parse_byte(&parser, tx[i]);
        if (result == PROTOCOL_PARSE_FRAME_READY &&
            protocol_frame_cmd(&parser) == PROTOCOL_CMD_STOP) {
            stop_count++;
        }
    }
    TEST_ASSERT_EQUAL_UINT16(1, stop_count);
}
