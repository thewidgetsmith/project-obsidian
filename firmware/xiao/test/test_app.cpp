/**
 * @file test_app.cpp
 * @brief Tests for the app boot sequence and summary (design D7).
 */

#include <unity.h>

#include <cstring>

#include "app.h"
#include "hal/hal.h"
#include "link_mgr.h"
#include "test_mock_hal.h"

// ─── app_init ───

void test_app_init_returns_true() {
    TEST_ASSERT_TRUE(app_init());
}

void test_app_init_logs_in_order() {
    app_init();
    static const char expected[] = "XIAO firmware starting\n"
                                   "wifi: AP obsidian-A1B2 channel 6\n"
                                   "wifi_mgr: OK\n"
                                   "link_mgr: OK\n"
                                   "web: http server on port 80\n"
                                   "web_server: OK\n"
                                   "dns: captive portal on 192.168.4.1\n"
                                   "captive_dns: OK\n"
                                   "XIAO firmware initialized \xE2\x80\x94 all subsystems ready\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, obsidian::hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(obsidian::hal::mock::log_len()));
}

// ─── app_loop_once ───

void test_app_loop_once_does_not_wait() {
    link_mgr_init();
    obsidian::hal::mock::set_now_ms(500);
    app_loop_once();
    TEST_ASSERT_EQUAL_UINT32(500, obsidian::hal::now_ms());
    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(obsidian::hal::mock::log_len()));
}

// ─── app_format_summary ───

void test_app_format_summary_ok() {
    char buf[64];
    static const char expected[] = "XIAO firmware initialized \xE2\x80\x94 all subsystems ready";
    const size_t len = app_format_summary(0, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(strlen(expected), static_cast<int>(len));
    TEST_ASSERT_EQUAL_STRING(expected, buf);
}

void test_app_format_summary_failed() {
    char buf[64];
    static const char expected[] = "XIAO firmware initialized \xE2\x80\x94 2 subsystem(s) FAILED";
    const size_t len = app_format_summary(2, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(strlen(expected), static_cast<int>(len));
    TEST_ASSERT_EQUAL_STRING(expected, buf);
}

void test_app_format_summary_short_buffer() {
    char buf[10];
    buf[0] = 'x';
    const size_t len = app_format_summary(0, buf, 10);
    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(len));
    TEST_ASSERT_EQUAL_CHAR('\0', buf[0]);
}