/**
 * @file web_server_idf.cpp
 * @brief ESP-IDF adapter for the web server (design D6).
 *
 * Thin calls into ESP-IDF only; the module (`src/web_server.cpp`) logs and
 * decides. The whole body is inside `#ifdef ESP_PLATFORM`; host tests link
 * the fake in `test/test_mock_net.cpp` instead.
 */

#include "web_server_idf.h"

#ifdef ESP_PLATFORM

#include "config.h"
#include "esp_http_server.h"
#include "web_server.h"

// ─── Embedded page ───

extern const char index_html_start[] asm("_binary_index_html_start");
extern const char index_html_end[] asm("_binary_index_html_end");

// ─── HTTP handlers ───

namespace {

httpd_handle_t s_server = nullptr;

esp_err_t root_get_handler(httpd_req_t* req) {
    if (httpd_resp_set_type(req, "text/html") != ESP_OK) {
        return ESP_FAIL;
    }
    const size_t len = static_cast<size_t>(index_html_end - index_html_start - 1);
    if (httpd_resp_send(req, index_html_start, static_cast<ssize_t>(len)) != ESP_OK) {
        return ESP_FAIL;
    }
    return ESP_OK;
}

esp_err_t status_get_handler(httpd_req_t* req) {
    char buf[CONFIG_WEB_STATUS_BUF_SIZE];
    const size_t n = web_server_status_json(false, buf, sizeof(buf));
    if (n == 0) {
        return httpd_resp_send_500(req);
    }
    if (httpd_resp_set_type(req, "application/json") != ESP_OK) {
        return ESP_FAIL;
    }
    if (httpd_resp_set_hdr(req, "Cache-Control", "no-store") != ESP_OK) {
        return ESP_FAIL;
    }
    if (httpd_resp_send(req, buf, static_cast<ssize_t>(n)) != ESP_OK) {
        return ESP_FAIL;
    }
    return ESP_OK;
}

const httpd_uri_t k_root_uri = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = root_get_handler,
    .user_ctx = nullptr,
};

const httpd_uri_t k_status_uri = {
    .uri = "/status",
    .method = HTTP_GET,
    .handler = status_get_handler,
    .user_ctx = nullptr,
};

} // namespace

// ─── Public API ───

bool web_server_idf_start(uint16_t port) {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.server_port = port;
    cfg.lru_purge_enable = true;
    cfg.max_uri_handlers = 8;

    if (httpd_start(&s_server, &cfg) != ESP_OK) {
        return false;
    }
    if (httpd_register_uri_handler(s_server, &k_root_uri) != ESP_OK) {
        httpd_stop(s_server);
        s_server = nullptr;
        return false;
    }
    if (httpd_register_uri_handler(s_server, &k_status_uri) != ESP_OK) {
        httpd_stop(s_server);
        s_server = nullptr;
        return false;
    }
    return true;
}

// Temporary stub for task 3.2; replace with the real implementation in task 3.3 (design D6).
bool web_server_idf_send_text(int fd, const char* text, size_t len) {
    (void)fd;
    (void)text;
    (void)len;
    return true;
}

#else

bool web_server_idf_start(uint16_t port) {
    (void)port;
    return true;
}

#endif // ESP_PLATFORM
