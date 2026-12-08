/**
 * @file wifi_mgr.h
 * @brief Wi-Fi manager stub for the XIAO ESP32-S3 firmware (design D6).
 *
 * Placeholder until `add-wifi-server` implements the real behaviour.
 */

#ifndef WIFI_MGR_H
#define WIFI_MGR_H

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

#endif // WIFI_MGR_H