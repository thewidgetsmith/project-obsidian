/**
 * @file wifi_mgr.h
 * @brief Wi-Fi access-point manager for the XIAO ESP32-S3 firmware (design D4).
 */

#ifndef WIFI_MGR_H
#define WIFI_MGR_H

#include <stddef.h>
#include <stdint.h>

// ─── Lifecycle ───

/**
 * @brief Initialise the Wi-Fi manager and start the access point.
 *
 * Reads the MAC address, formats the SSID and starts the access point
 * through the `wifi_mgr_idf_*` adapter. Logs one line on success
 * (`wifi: AP <ssid> channel <n>`) or `wifi: AP start failed` and returns
 * false on error.
 *
 * @return true on success, false if the MAC read or the AP start failed.
 */
bool wifi_mgr_init();

/**
 * @brief Service the Wi-Fi manager.
 *
 * Polls the joined station count at most once per
 * `CONFIG_WIFI_STA_POLL_MS` and logs a line when it changes. Does nothing
 * until `wifi_mgr_init()` succeeded.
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