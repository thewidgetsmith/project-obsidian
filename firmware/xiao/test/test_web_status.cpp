/**
 * @file test_web_status.cpp
 * @brief Tests for the status formatter (design D3, task 2.1).
 */
#include <string.h>

#include "config.h"
#include "web_status.h"

#include "unity.h"

// ─── Helpers ───

/**
 * @brief Build a status snapshot with the given fields.
 * @return A snapshot with all fields set to the arguments.
 */
static web_status_t make_status(bool link, bool have_battery, uint16_t voltage_mv,
                                int16_t current_ma, uint8_t flags, bool ctl, link_reason_t reason,
                                bool ever_rx, uint32_t silent_ms, uint8_t peer_version) {
    web_status_t s;
    s.link = link;
    s.have_battery = have_battery;
    s.voltage_mv = voltage_mv;
    s.current_ma = current_ma;
    s.flags = flags;
    s.ctl = ctl;
    s.reason = reason;
    s.ever_rx = ever_rx;
    s.silent_ms = silent_ms;
    s.peer_version = peer_version;
    return s;
}

// ─── Tests ───

void test_web_status_link_up() {
    const web_status_t s =
        make_status(true, true, 7412, 350, 0, false, LINK_REASON_NONE, true, 0, 0);
    char buf[192];
    const size_t n = web_status_format(&s, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(85, n);
    TEST_ASSERT_EQUAL_STRING(
        "{\"v\":1,\"link\":true,\"mv\":7412,\"ma\":350,\"flags\":0,\"ctl\":false,\"err\":\"\","
        "\"err_detail\":\"\"}",
        buf);
}

void test_web_status_link_down_silent() {
    const web_status_t s =
        make_status(false, true, 7400, -20, 1, false, LINK_REASON_NO_REPLY, true, 1520, 0);
    char buf[192];
    const size_t n = web_status_format(&s, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(130, n);
    TEST_ASSERT_EQUAL_STRING(
        "{\"v\":1,\"link\":false,\"mv\":7400,\"ma\":-20,\"flags\":1,\"ctl\":false,"
        "\"err\":\"link_down\",\"err_detail\":\"motor controller silent for 1520 ms\"}",
        buf);
}

void test_web_status_link_down_since_boot() {
    const web_status_t s =
        make_status(false, false, 0, 0, 0, false, LINK_REASON_NO_REPLY, false, 0, 0);
    char buf[192];
    const size_t n = web_status_format(&s, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(140, n);
    TEST_ASSERT_EQUAL_STRING(
        "{\"v\":1,\"link\":false,\"mv\":null,\"ma\":null,\"flags\":null,\"ctl\":false,"
        "\"err\":\"link_down\",\"err_detail\":\"no reply from motor controller since boot\"}",
        buf);
}

void test_web_status_version_mismatch() {
    const web_status_t s =
        make_status(false, false, 0, 0, 0, false, LINK_REASON_VERSION_MISMATCH, true, 0, 2);
    char buf[192];
    const size_t n = web_status_format(&s, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(139, n);
    TEST_ASSERT_EQUAL_STRING(
        "{\"v\":1,\"link\":false,\"mv\":null,\"ma\":null,\"flags\":null,\"ctl\":false,"
        "\"err\":\"link_version\",\"err_detail\":\"motor controller protocol v2, XIAO v1\"}",
        buf);
}

void test_web_status_ctl_true() {
    const web_status_t s =
        make_status(true, true, 7412, 350, 0, true, LINK_REASON_NONE, true, 0, 0);
    char buf[192];
    const size_t n = web_status_format(&s, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(84, n);
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"ctl\":true"));
}

void test_web_status_short_buffer() {
    const web_status_t s =
        make_status(true, true, 7412, 350, 0, false, LINK_REASON_NONE, true, 0, 0);
    char buf[16];
    const size_t n = web_status_format(&s, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT(0, n);
    TEST_ASSERT_EQUAL_STRING("", buf);
}
