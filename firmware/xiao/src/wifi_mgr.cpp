/**
 * @file wifi_mgr.cpp
 * @brief Wi-Fi manager stub (design D6).
 *
 * Compiles on the host against the mock HAL: no ESP-IDF includes.
 */

#include "wifi_mgr.h"
#include "config.h"

#include <cstring>

static_assert(sizeof(CONFIG_WIFI_AP_PASSWORD) - 1 >= 8 && sizeof(CONFIG_WIFI_AP_PASSWORD) - 1 <= 63,
              "WPA2 password must be 8-63 characters");

// ─── Lifecycle ───

bool wifi_mgr_init() {
    // TODO(add-wifi-server): start Wi-Fi / AP setup here.
    return true;
}

void wifi_mgr_poll() {
    // TODO(add-wifi-server): service the Wi-Fi state machine here.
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