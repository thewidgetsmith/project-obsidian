/**
 * @file wifi_mgr.h
 * @brief Wi-Fi manager stub for the XIAO ESP32-S3 firmware (design D6).
 *
 * Placeholder until `add-wifi-server` implements the real behaviour.
 */

#ifndef WIFI_MGR_H
#define WIFI_MGR_H

#include <stddef.h>
#include <stdint.h>

// ─── Lifecycle ───

/**
 * @brief Initialise the Wi-Fi manager.
 * @return true on success (always true in the stub).
 */
bool wifi_mgr_init();

/**
 * @brief Service the Wi-Fi manager. Does nothing yet.
 */
void wifi_mgr_poll();

// ─── SSID formatting ───

/**
 * @brief Format the AP SSID from the last two MAC bytes.
 *
 * Writes `CONFIG_WIFI_AP_SSID_PREFIX` followed by `mac[4]` and `mac[5]`
 * as two uppercase hex digits each, then NUL.
 *
 * @param mac     6-byte MAC address; only bytes 4 and 5 are used.
 * @param buf     Output buffer for the NUL-terminated SSID.
 * @param len     Size of `buf` in bytes.
 * @return Length of the SSID without the NUL, or 0 if `len` is too small
 *         (in which case `buf[0]` is set to '\0' when `len > 0`).
 */
size_t wifi_mgr_format_ssid(const uint8_t mac[6], char* buf, size_t len);

#endif // WIFI_MGR_H