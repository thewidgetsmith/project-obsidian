/**
 * @file wifi_mgr_idf.cpp
 * @brief ESP-IDF adapter for the Wi-Fi access point (design D2).
 *
 * Thin calls into ESP-IDF only; the module (`src/wifi_mgr.cpp`) logs and
 * decides. The whole body is inside `#ifdef ESP_PLATFORM`; host tests link
 * the fake in `test/test_mock_net.cpp` instead.
 */

#include "wifi_mgr_idf.h"

#include <cstring>

#ifdef ESP_PLATFORM
#include "esp_event.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

bool wifi_mgr_idf_read_mac(uint8_t mac[6]) {
    return esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP) == ESP_OK;
}

bool wifi_mgr_idf_start_ap(const char* ssid, const char* password, uint8_t channel,
                           uint8_t max_sta) {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        err = nvs_flash_erase();
        if (err != ESP_OK) {
            return false;
        }
        err = nvs_flash_init();
        if (err != ESP_OK) {
            return false;
        }
    } else if (err != ESP_OK) {
        return false;
    }

    if (esp_netif_init() != ESP_OK) {
        return false;
    }
    if (esp_event_loop_create_default() != ESP_OK) {
        return false;
    }
    if (esp_netif_create_default_wifi_ap() == nullptr) {
        return false;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    if (esp_wifi_init(&cfg) != ESP_OK) {
        return false;
    }

    wifi_config_t wc = {};
    strncpy(reinterpret_cast<char*>(wc.ap.ssid), ssid, sizeof(wc.ap.ssid) - 1);
    if (password != nullptr) {
        strncpy(reinterpret_cast<char*>(wc.ap.password), password, sizeof(wc.ap.password) - 1);
    }
    wc.ap.ssid_len = static_cast<uint8_t>(strlen(ssid));
    wc.ap.channel = channel;
    wc.ap.max_connection = max_sta;
    wc.ap.authmode = WIFI_AUTH_WPA2_PSK;
    wc.ap.pmf_cfg.required = false;

    if (esp_wifi_set_mode(WIFI_MODE_AP) != ESP_OK) {
        return false;
    }
    if (esp_wifi_set_config(WIFI_IF_AP, &wc) != ESP_OK) {
        return false;
    }
    if (esp_wifi_start() != ESP_OK) {
        return false;
    }
    if (esp_wifi_set_ps(WIFI_PS_NONE) != ESP_OK) {
        return false;
    }
    return true;
}

int wifi_mgr_idf_station_count() {
    wifi_sta_list_t list = {};
    return esp_wifi_ap_get_sta_list(&list) == ESP_OK ? static_cast<int>(list.num) : -1;
}

#endif // ESP_PLATFORM
