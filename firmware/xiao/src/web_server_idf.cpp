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

#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "config.h"
#include "esp_http_server.h"
#include "hal/hal.h"
#include "lwip/sockets.h"
#include "web_ctl.h"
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

static esp_err_t redirect_404(httpd_req_t* req, httpd_err_code_t) {
    if (httpd_resp_set_status(req, "303 See Other") != ESP_OK) {
        return ESP_FAIL;
    }
    if (httpd_resp_set_hdr(req, "Location", CONFIG_CAPTIVE_PORTAL_URI) != ESP_OK) {
        return ESP_FAIL;
    }
    if (httpd_resp_send(req, "Redirect to the rover", HTTPD_RESP_USE_STRLEN) != ESP_OK) {
        return ESP_FAIL;
    }
    return ESP_OK;
}

const httpd_uri_t k_root_uri = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = root_get_handler,
    .user_ctx = nullptr,
    .is_websocket = false,
    .handle_ws_control_frames = false,
    .supported_subprotocol = nullptr,
    .ws_post_handshake_cb = nullptr,
};

const httpd_uri_t k_status_uri = {
    .uri = "/status",
    .method = HTTP_GET,
    .handler = status_get_handler,
    .user_ctx = nullptr,
    .is_websocket = false,
    .handle_ws_control_frames = false,
    .supported_subprotocol = nullptr,
    .ws_post_handshake_cb = nullptr,
};

// ─── WebSocket ───

static void on_close(httpd_handle_t hd, int fd) {
    (void)hd;
    web_ctl_on_close(fd);
    close(fd);
}

// ESP-IDF 6.1 performs the WebSocket handshake itself and does not call the
// URI handler for it; ws_post_handshake_cb is where the controller slot is
// claimed (design D3/D6 intent). Returning ESP_FAIL closes the session and
// triggers close_fn.
static esp_err_t ws_post_handshake_cb(httpd_req_t* req) {
    const int fd = httpd_req_to_sockfd(req);
    if (web_ctl_on_open(fd, obsidian::hal::now_ms())) {
        return ESP_OK;
    }
    // Slot busy: send the 4001 close frame, then fail so the session closes.
    // Pins the hard-coded big-endian close-code bytes in the busy close frame
    // (k_busy below) to CONFIG_WEB_WS_CLOSE_BUSY; if the macro changes this fails.
    static_assert(CONFIG_WEB_WS_CLOSE_BUSY == 0x0FA1,
                  "CONFIG_WEB_WS_CLOSE_BUSY must stay 4001 (0x0FA1 big-endian)");
    httpd_ws_frame_t frame = {};
    static const uint8_t k_busy[] = {0x0F, 0xA1}; // 4001 big-endian
    uint8_t payload[sizeof(k_busy) + sizeof("controller busy") - 1];
    memcpy(payload, k_busy, sizeof(k_busy));
    memcpy(payload + sizeof(k_busy), "controller busy", sizeof("controller busy") - 1);
    frame.type = HTTPD_WS_TYPE_CLOSE;
    frame.payload = payload;
    frame.len = sizeof(payload);
    httpd_ws_send_frame(req, &frame);
    return ESP_FAIL;
}

static esp_err_t ws_handler(httpd_req_t* req) {
    const int fd = httpd_req_to_sockfd(req);

    if (req->method == HTTP_GET) {
        // A plain HTTP GET (e.g. a browser navigating to /ws) is the only
        // thing that can reach this handler with method HTTP_GET: real
        // handshakes are handled by ESP-IDF without calling the handler. It
        // carries no Upgrade header and is not a WebSocket connection, so
        // reject it with 400 instead of holding the connection open.
        char upgrade[16];
        if (httpd_req_get_hdr_value_str(req, "Upgrade", upgrade, sizeof(upgrade)) != ESP_OK ||
            strcasecmp(upgrade, "websocket") != 0) {
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, NULL);
        }
        return ESP_OK;
    }

    httpd_ws_frame_t f = {};
    if (httpd_ws_recv_frame(req, &f, 0) != ESP_OK) {
        return ESP_FAIL;
    }
    if (f.len > CONFIG_WEB_WS_RX_MAX) {
        return ESP_FAIL;
    }
    // Fragmented commands are not supported: a text message split into
    // fragments arrives as separate frames, and parsing a fragment as a whole
    // command would silently count it as BAD. Close instead of parsing a
    // partial command (same treatment as over-length frames).
    if (!f.final) {
        return ESP_FAIL;
    }
    uint8_t buf[CONFIG_WEB_WS_RX_MAX];
    f.payload = buf;
    if (httpd_ws_recv_frame(req, &f, f.len) != ESP_OK) {
        return ESP_FAIL;
    }
    if (f.type == HTTPD_WS_TYPE_TEXT) {
        web_ctl_on_frame(fd, reinterpret_cast<const char*>(buf), f.len, obsidian::hal::now_ms());
    }
    return ESP_OK;
}

struct ws_send_arg {
    int fd;
    size_t len;
    char data[CONFIG_WEB_STATUS_BUF_SIZE];
};

static void ws_send_work(void* arg) {
    ws_send_arg* p = static_cast<ws_send_arg*>(arg);
    httpd_ws_frame_t frame = {};
    frame.type = HTTPD_WS_TYPE_TEXT;
    frame.payload = reinterpret_cast<uint8_t*>(p->data);
    frame.len = static_cast<uint32_t>(p->len);
    // Result intentionally ignored: the client may have closed; nothing to do
    // on the server side (the main loop owns all logging).
    httpd_ws_send_frame_async(s_server, p->fd, &frame);
    free(arg);
}

} // namespace

// ─── Public API ───

bool web_server_idf_start(uint16_t port) {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.server_port = port;
    cfg.lru_purge_enable = true;
    cfg.max_uri_handlers = 8;
    cfg.close_fn = on_close;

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
    httpd_uri_t ws = {};
    ws.uri = "/ws";
    ws.method = HTTP_GET;
    ws.handler = ws_handler;
    ws.is_websocket = true;
    ws.ws_post_handshake_cb = ws_post_handshake_cb;
    if (httpd_register_uri_handler(s_server, &ws) != ESP_OK) {
        httpd_stop(s_server);
        s_server = nullptr;
        return false;
    }
    if (httpd_register_err_handler(s_server, HTTPD_404_NOT_FOUND, redirect_404) != ESP_OK) {
        httpd_stop(s_server);
        s_server = nullptr;
        return false;
    }
    return true;
}

bool web_server_idf_send_text(int fd, const char* text, size_t len) {
    if (s_server == nullptr) {
        return false;
    }
    if (len > CONFIG_WEB_STATUS_BUF_SIZE) {
        return false;
    }
    ws_send_arg* p = static_cast<ws_send_arg*>(malloc(sizeof(ws_send_arg)));
    if (p == nullptr) {
        return false;
    }
    p->fd = fd;
    p->len = len;
    memcpy(p->data, text, len);
    if (httpd_queue_work(s_server, ws_send_work, p) != ESP_OK) {
        free(p);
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
