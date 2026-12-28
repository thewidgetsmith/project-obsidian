/**
 * @file web_server_idf.cpp
 * @brief ESP-IDF adapter for the web server (design D6).
 *
 * Implements `web_server_idf_start()` behind `#ifdef ESP_PLATFORM`.
 * The full implementation with HTTP handlers is added in task 3.4.
 */

#include "web_server_idf.h"

#ifdef ESP_PLATFORM

#include "esp_http_server.h"

namespace {
httpd_handle_t s_server = nullptr;
} // namespace

bool web_server_idf_start(uint16_t port) {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.server_port = port;
    cfg.lru_purge_enable = true;
    cfg.max_uri_handlers = 8;

    if (httpd_start(&s_server, &cfg) != ESP_OK) {
        return false;
    }

    return true;
}

#else

bool web_server_idf_start(uint16_t port) {
    (void)port;
    return true;
}

#endif // ESP_PLATFORM
