/**
 * @file wifi_mgr.cpp
 * @brief Wi-Fi access-point manager (design D4).
 *
 * Compiles on the host against the mock HAL and the network mock: no
 * ESP-IDF includes. The ESP-IDF calls live behind the `wifi_mgr_idf_*`
 * adapter API.
 */

#include "wifi_mgr.h"
#include "config.h"
#include "hal/hal.h"
#include "utils/utils.h"
#include "wifi_mgr_idf.h"

#include <cstring>

static_assert(sizeof(CONFIG_WIFI_AP_PASSWORD) - 1 >= 8 && sizeof(CONFIG_WIFI_AP_PASSWORD) - 1 <= 63,
              "WPA2 password must be 8-63 characters");

using namespace obsidian;

namespace {
// ─── State ───

bool g_started = false;          ///< AP started successfully
int g_last_sta_count = 0;        ///< Station count of the last log line
uint32_t g_last_sta_poll_ms = 0; ///< Time of the last station-count poll
char g_ssid[33] = {0};           ///< SSID broadcast by the access point
} // namespace

// ─── Lifecycle ───

bool wifi_mgr_init() {
    g_started = false;
    g_last_sta_count = 0;
    g_last_sta_poll_ms = 0;
    g_ssid[0] = '\0';

    uint8_t mac[6];
    if (!wifi_mgr_idf_read_mac(mac)) {
        utils::log_println("wifi: AP start failed");
        return false;
    }

    wifi_mgr_format_ssid(mac, g_ssid, sizeof(g_ssid));

    if (!wifi_mgr_idf_start_ap(g_ssid, CONFIG_WIFI_AP_PASSWORD, CONFIG_WIFI_AP_CHANNEL,
                               CONFIG_WIFI_AP_MAX_STA)) {
        utils::log_println("wifi: AP start failed");
        return false;
    }

    char channel[11];
    utils::log_print("wifi: AP ");
    utils::log_print(g_ssid);
    utils::log_print(" channel ");
    utils::format_u32(CONFIG_WIFI_AP_CHANNEL, channel, sizeof(channel));
    utils::log_println(channel);

    g_started = true;
    g_last_sta_poll_ms = obsidian::hal::now_ms();
    return true;
}

void wifi_mgr_poll() {
    if (!g_started) {
        return;
    }

    const uint32_t now = obsidian::hal::now_ms();
    if (now - g_last_sta_poll_ms < CONFIG_WIFI_STA_POLL_MS) {
        return;
    }
    g_last_sta_poll_ms = now;

    const int n = wifi_mgr_idf_station_count();
    if (n >= 0 && n != g_last_sta_count) {
        char count[11];
        utils::log_print("wifi: stations ");
        utils::format_u32(static_cast<uint32_t>(n), count, sizeof(count));
        utils::log_println(count);
        g_last_sta_count = n;
    }
}

// ─── SSID formatting ───

size_t wifi_mgr_format_ssid(const uint8_t mac[6], char* buf, size_t len) {
    static const char hex[] = "0123456789ABCDEF";
    const size_t prefix_len = std::strlen(CONFIG_WIFI_AP_SSID_PREFIX);

    if (prefix_len + 4 + 1 > len) {
        if (len > 0) {
            buf[0] = '\0'; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        }
        return 0;
    }

    std::memcpy(buf, CONFIG_WIFI_AP_SSID_PREFIX, prefix_len);
    size_t pos = prefix_len;
    buf[pos] = hex[mac[4] >> 4]; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    pos++;
    buf[pos] = hex[mac[4] & 0x0F]; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    pos++;
    buf[pos] = hex[mac[5] >> 4]; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    pos++;
    buf[pos] = hex[mac[5] & 0x0F]; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    pos++;
    buf[pos] = '\0'; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)

    return pos;
}
