/**
 * @file wifi_mgr_idf.h
 * @brief Host-safe adapter API for the Wi-Fi access point (design D1).
 *
 * Declared in the global namespace; implemented in `src/wifi_mgr_idf.cpp`
 * behind `#ifdef ESP_PLATFORM` and faked in `test/test_mock_net.cpp`.
 */

#ifndef WIFI_MGR_IDF_H
#define WIFI_MGR_IDF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// ─── Wi-Fi access point ───

/**
 * @brief Read the soft-AP MAC address.
 * @param mac 6-byte buffer receiving the MAC address.
 * @return true on success, false on error.
 */
bool wifi_mgr_idf_read_mac(uint8_t mac[6]);

/**
 * @brief Start the Wi-Fi access point.
 * @param ssid     SSID to broadcast.
 * @param password WPA2 password (NULL or "" for open).
 * @param channel  2.4 GHz channel.
 * @param max_sta  Maximum number of joined stations.
 * @return true on success, false on any error.
 */
bool wifi_mgr_idf_start_ap(const char* ssid, const char* password, uint8_t channel,
                           uint8_t max_sta);

/**
 * @brief Number of stations currently joined to the access point.
 * @return Station count, or -1 on error.
 */
int wifi_mgr_idf_station_count();

#endif // WIFI_MGR_IDF_H
