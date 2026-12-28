/**
 * @file test_wifi_mgr.cpp
 * @brief Tests for the Wi-Fi manager (design D7).
 */

#include <unity.h>

#include "wifi_mgr.h"

// ─── SSID formatting ───

void test_wifi_mgr_format_ssid() {
    const uint8_t mac[6] = {0x34, 0x85, 0x18, 0x00, 0xA1, 0xB2};
    char buf[33];

    size_t len = wifi_mgr_format_ssid(mac, buf, sizeof(buf));

    TEST_ASSERT_EQUAL_UINT(13, len);
    TEST_ASSERT_EQUAL_STRING("obsidian-A1B2", buf);
}

void test_wifi_mgr_format_ssid_exact_buffer() {
    const uint8_t mac[6] = {0x34, 0x85, 0x18, 0x00, 0xA1, 0xB2};
    char buf[14];

    size_t len = wifi_mgr_format_ssid(mac, buf, sizeof(buf));

    TEST_ASSERT_EQUAL_UINT(13, len);
    TEST_ASSERT_EQUAL_STRING("obsidian-A1B2", buf);
}

void test_wifi_mgr_format_ssid_short_buffer() {
    const uint8_t mac[6] = {0x34, 0x85, 0x18, 0x00, 0xA1, 0xB2};
    char buf[13];

    size_t len = wifi_mgr_format_ssid(mac, buf, sizeof(buf));

    TEST_ASSERT_EQUAL_UINT(0, len);
    TEST_ASSERT_EQUAL_STRING("", buf);
}