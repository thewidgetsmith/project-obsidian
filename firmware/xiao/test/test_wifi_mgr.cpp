/**
 * @file test_wifi_mgr.cpp
 * @brief Tests for the Wi-Fi manager (design D7).
 */

#include <unity.h>

#include <cstring>

#include "test_mock_hal.h"
#include "test_mock_net.h"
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

// ─── wifi_mgr_init ───

void test_wifi_mgr_init_starts_ap() {
    TEST_ASSERT_TRUE(wifi_mgr_init());

    TEST_ASSERT_EQUAL_UINT(1, static_cast<int>(mock_net::start_ap_calls()));
    TEST_ASSERT_EQUAL_STRING("obsidian-A1B2", mock_net::last_ssid());
    TEST_ASSERT_EQUAL_STRING("0b51d1a0", mock_net::last_password());
    TEST_ASSERT_EQUAL_UINT(6, static_cast<int>(mock_net::last_channel()));
    TEST_ASSERT_EQUAL_UINT(4, static_cast<int>(mock_net::last_max_sta()));

    static const char expected[] = "wifi: AP obsidian-A1B2 channel 6\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, obsidian::hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(obsidian::hal::mock::log_len()));
}

void test_wifi_mgr_init_mac_fail() {
    mock_net::set_read_mac_ok(false);

    TEST_ASSERT_FALSE(wifi_mgr_init());
    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(mock_net::start_ap_calls()));

    static const char expected[] = "wifi: AP start failed\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, obsidian::hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(obsidian::hal::mock::log_len()));
}

void test_wifi_mgr_init_start_fail() {
    mock_net::set_start_ap_ok(false);

    TEST_ASSERT_FALSE(wifi_mgr_init());

    static const char expected[] = "wifi: AP start failed\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, obsidian::hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(obsidian::hal::mock::log_len()));
}

// ─── wifi_mgr_poll ───

void test_wifi_mgr_poll_logs_station_changes() {
    TEST_ASSERT_TRUE(wifi_mgr_init());
    obsidian::hal::mock::log_clear();

    mock_net::set_station_count(1);
    obsidian::hal::mock::set_now_ms(1000);
    wifi_mgr_poll();

    mock_net::set_station_count(0);
    obsidian::hal::mock::set_now_ms(2000);
    wifi_mgr_poll();

    obsidian::hal::mock::set_now_ms(3000);
    wifi_mgr_poll();

    static const char expected[] = "wifi: stations 1\nwifi: stations 0\n";
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, obsidian::hal::mock::log_data(), strlen(expected));
    TEST_ASSERT_EQUAL_UINT(static_cast<int>(strlen(expected)),
                           static_cast<int>(obsidian::hal::mock::log_len()));
}

void test_wifi_mgr_poll_once_per_second() {
    TEST_ASSERT_TRUE(wifi_mgr_init());
    obsidian::hal::mock::log_clear();

    mock_net::set_station_count(1);
    obsidian::hal::mock::set_now_ms(999);
    wifi_mgr_poll();

    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(mock_net::station_count_calls()));
    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(obsidian::hal::mock::log_len()));
}

void test_wifi_mgr_poll_after_failed_init_idle() {
    mock_net::set_start_ap_ok(false);
    TEST_ASSERT_FALSE(wifi_mgr_init());

    obsidian::hal::mock::set_now_ms(5000);
    wifi_mgr_poll();

    TEST_ASSERT_EQUAL_UINT(0, static_cast<int>(mock_net::station_count_calls()));
}