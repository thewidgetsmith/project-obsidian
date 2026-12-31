/**
 * @file test_mock_net.cpp
 * @brief Mock `*_idf.h` adapter implementation and test controls (design D5).
 *
 * Replaces the real ESP-IDF adapters at link time in host test builds.
 * `wifi_mgr_idf_start_ap` copies ssid and password into static buffers and
 * records channel/max_sta even when set to fail.
 */

#include "test_mock_net.h"

#include <web_server_idf.h>
#include <wifi_mgr_idf.h>

#include <string.h>

namespace {

constexpr size_t kSsidSize = 33;
constexpr size_t kPasswordSize = 65;

uint8_t g_mac[6] = {0x34, 0x85, 0x18, 0x00, 0xA1, 0xB2};
bool g_read_mac_ok = true;
bool g_start_ap_ok = true;
uint16_t g_start_ap_calls = 0;
char g_last_ssid[kSsidSize] = "";
char g_last_password[kPasswordSize] = "";
uint8_t g_last_channel = 0;
uint8_t g_last_max_sta = 0;
int g_station_count = 0;
uint16_t g_station_count_calls = 0;
bool g_web_start_ok = true;
uint16_t g_web_start_calls = 0;
uint16_t g_last_web_port = 0;
bool g_ws_send_ok = true;
uint16_t g_ws_send_calls = 0;
int g_last_ws_fd = -1;
constexpr size_t kWsTextSize = 256;
char g_last_ws_text[kWsTextSize] = "";

} // namespace

namespace mock_net {

void reset() {
    const uint8_t default_mac[6] = {0x34, 0x85, 0x18, 0x00, 0xA1, 0xB2};
    memcpy(g_mac, default_mac, 6);
    g_read_mac_ok = true;
    g_start_ap_ok = true;
    g_start_ap_calls = 0;
    g_last_ssid[0] = '\0';
    g_last_password[0] = '\0';
    g_last_channel = 0;
    g_last_max_sta = 0;
    g_station_count = 0;
    g_station_count_calls = 0;
    g_web_start_ok = true;
    g_web_start_calls = 0;
    g_last_web_port = 0;
    g_ws_send_ok = true;
    g_ws_send_calls = 0;
    g_last_ws_fd = -1;
    g_last_ws_text[0] = '\0';
}

void set_mac(const uint8_t mac[6]) {
    memcpy(g_mac, mac, 6);
}

void set_read_mac_ok(bool ok) {
    g_read_mac_ok = ok;
}

void set_start_ap_ok(bool ok) {
    g_start_ap_ok = ok;
}

uint16_t start_ap_calls() {
    return g_start_ap_calls;
}

const char* last_ssid() {
    return g_last_ssid;
}

const char* last_password() {
    return g_last_password;
}

uint8_t last_channel() {
    return g_last_channel;
}

uint8_t last_max_sta() {
    return g_last_max_sta;
}

void set_station_count(int n) {
    g_station_count = n;
}

uint16_t station_count_calls() {
    return g_station_count_calls;
}

void set_web_start_ok(bool ok) {
    g_web_start_ok = ok;
}

uint16_t web_start_calls() {
    return g_web_start_calls;
}

uint16_t last_web_port() {
    return g_last_web_port;
}

void set_ws_send_ok(bool ok) {
    g_ws_send_ok = ok;
}

uint16_t ws_send_calls() {
    return g_ws_send_calls;
}

int last_ws_fd() {
    return g_last_ws_fd;
}

const char* last_ws_text() {
    return g_last_ws_text;
}

} // namespace mock_net

// ─── Faked adapter functions (global namespace) ───

bool wifi_mgr_idf_read_mac(uint8_t mac[6]) {
    if (!g_read_mac_ok) {
        return false;
    }
    memcpy(mac, g_mac, 6);
    return true;
}

bool wifi_mgr_idf_start_ap(const char* ssid, const char* password, uint8_t channel,
                           uint8_t max_sta) {
    g_start_ap_calls++;
    strncpy(g_last_ssid, ssid, kSsidSize - 1);
    g_last_ssid[kSsidSize - 1] = '\0';
    strncpy(g_last_password, password, kPasswordSize - 1);
    g_last_password[kPasswordSize - 1] = '\0';
    g_last_channel = channel;
    g_last_max_sta = max_sta;
    return g_start_ap_ok;
}

int wifi_mgr_idf_station_count() {
    g_station_count_calls++;
    return g_station_count;
}

bool web_server_idf_start(uint16_t port) {
    g_web_start_calls++;
    g_last_web_port = port;
    return g_web_start_ok;
}

bool web_server_idf_send_text(int fd, const char* text, size_t len) {
    g_ws_send_calls++;
    g_last_ws_fd = fd;
    size_t n = len < kWsTextSize - 1 ? len : kWsTextSize - 1;
    if (text != nullptr) {
        memcpy(g_last_ws_text, text, n);
    }
    g_last_ws_text[n] = '\0';
    return g_ws_send_ok;
}
