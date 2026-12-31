/**
 * @file test_mock_net.h
 * @brief Test-only controls for the network mock (design D5).
 *
 * Host fake of every `*_idf.h` API. Namespace `mock_net` for the controls;
 * the faked functions keep their global names. Implemented in
 * `test/test_mock_net.cpp`.
 */

#ifndef TEST_MOCK_NET_H
#define TEST_MOCK_NET_H

#include <stdint.h>

namespace mock_net {

// ─── Controls ───

/**
 * @brief Reset all mock state to defaults.
 */
void reset();

/**
 * @brief Set the MAC address returned by `wifi_mgr_idf_read_mac`.
 * @param mac 6-byte MAC address. Default 34:85:18:00:A1:B2.
 */
void set_mac(const uint8_t mac[6]);

/**
 * @brief Set whether `wifi_mgr_idf_read_mac` succeeds.
 * @param ok true for success (default), false for error.
 */
void set_read_mac_ok(bool ok);

/**
 * @brief Set whether `wifi_mgr_idf_start_ap` succeeds.
 * @param ok true for success (default), false for error.
 */
void set_start_ap_ok(bool ok);

/**
 * @brief Number of `wifi_mgr_idf_start_ap` calls since the last reset.
 * @return Call count.
 */
uint16_t start_ap_calls();

/**
 * @brief SSID passed to the last `wifi_mgr_idf_start_ap` call.
 * @return SSID string, or "" before the first call.
 */
const char* last_ssid();

/**
 * @brief Password passed to the last `wifi_mgr_idf_start_ap` call.
 * @return Password string, or "" before the first call.
 */
const char* last_password();

/**
 * @brief Channel passed to the last `wifi_mgr_idf_start_ap` call.
 * @return Channel, or 0 before the first call.
 */
uint8_t last_channel();

/**
 * @brief Max stations passed to the last `wifi_mgr_idf_start_ap` call.
 * @return Max station count, or 0 before the first call.
 */
uint8_t last_max_sta();

/**
 * @brief Set the station count returned by `wifi_mgr_idf_station_count`.
 * @param n Station count. Default 0.
 */
void set_station_count(int n);

/**
 * @brief Number of `wifi_mgr_idf_station_count` calls since the last reset.
 * @return Call count.
 */
uint16_t station_count_calls();

/**
 * @brief Set whether `web_server_idf_start` succeeds.
 * @param ok true for success (default), false for error.
 */
void set_web_start_ok(bool ok);

/**
 * @brief Number of `web_server_idf_start` calls since the last reset.
 * @return Call count.
 */
uint16_t web_start_calls();

/**
 * @brief Port passed to the last `web_server_idf_start` call.
 * @return Port, or 0 before the first call.
 */
uint16_t last_web_port();

/**
 * @brief Set whether `web_server_idf_send_text` succeeds.
 * @param ok true for success (default), false for error.
 */
void set_ws_send_ok(bool ok);

/**
 * @brief Number of `web_server_idf_send_text` calls since the last reset.
 * @return Call count.
 */
uint16_t ws_send_calls();

/**
 * @brief File descriptor passed to the last `web_server_idf_send_text` call.
 * @return fd, or -1 before the first call.
 */
int last_ws_fd();

/**
 * @brief Text passed to the last `web_server_idf_send_text` call.
 * @return Copied text (at most 255 bytes), or "" before the first call.
 */
const char* last_ws_text();

} // namespace mock_net

#endif // TEST_MOCK_NET_H
