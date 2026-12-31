/**
 * @file web_server.cpp
 * @brief Web server module: HTTP status endpoint (design D5).
 *
 * Compiles on the host against the mock HAL and the network mock: no
 * ESP-IDF includes. The ESP-IDF calls live behind the `web_server_idf_*`
 * adapter API.
 */

#include "web_server.h"

#include <cstring>

#include "config.h"
#include "hal/hal.h"
#include "link_mgr.h"
#include "utils/utils.h"
#include "web_ctl.h"
#include "web_server_idf.h"
#include "web_status.h"

using namespace obsidian;

// ─── Module state ───

namespace {

web_status_t g_snapshot;     ///< Current status snapshot (guarded by critical section)
uint32_t g_last_snapshot_ms; ///< Time of the last snapshot publish
uint32_t g_last_push_ms;     ///< Time of the last status push to the controller
bool g_started = false;      ///< Server started successfully

/**
 * @brief Fill a local snapshot from link state and publish it under the
 *        critical section (design D5).
 */
void publish_snapshot() {
    web_status_t local = {};

    link_state_t state = {};
    link_mgr_get_state(&state);
    local.link = state.up;
    local.reason = state.reason;
    local.ever_rx = state.ever_rx;
    local.silent_ms = state.ms_since_uplink;
    local.peer_version = state.peer_version;

    link_battery_t battery = {};
    if (link_mgr_get_battery(&battery)) {
        local.have_battery = true;
        local.voltage_mv = battery.voltage_mv;
        local.current_ma = battery.current_ma;
        local.flags = battery.flags;
    }

    local.ctl = false;

    hal::critical_enter();
    g_snapshot = local;
    hal::critical_exit();
}

} // namespace

// ─── Public API ───

bool web_server_init() {
    web_ctl_init();

    g_started = false;
    publish_snapshot();
    g_last_snapshot_ms = hal::now_ms();
    g_last_push_ms = hal::now_ms();

    if (!web_server_idf_start(CONFIG_WEB_HTTP_PORT)) {
        utils::log_println("web: http server failed");
        return false;
    }

    char port[6];
    utils::format_u32(CONFIG_WEB_HTTP_PORT, port, sizeof(port));
    utils::log_print("web: http server on port ");
    utils::log_println(port);

    g_started = true;
    return true;
}

void web_server_poll() {
    if (!g_started) {
        return;
    }

    const uint32_t now = hal::now_ms();
    if (now - g_last_snapshot_ms >= CONFIG_WEB_SNAPSHOT_MS) {
        publish_snapshot();
        g_last_snapshot_ms = now;
    }

    web_ctl_poll(now);

    // Unsigned 32-bit subtraction wraps intentionally and correctly (same
    // deliberate signed-difference style as web_ctl.cpp).
    if (now - g_last_push_ms >= CONFIG_WEB_STATUS_PUSH_MS) {
        g_last_push_ms = now;
        const int fd = web_ctl_controller_fd();
        if (fd >= 0) {
            char buf[CONFIG_WEB_STATUS_BUF_SIZE];
            const size_t n = web_server_status_json(true, buf, sizeof(buf));
            if (n > 0) {
                web_server_idf_send_text(fd, buf, n);
            }
        }
    }
}

size_t web_server_status_json(bool ctl, char* buf, size_t len) {
    web_status_t local = {};
    hal::critical_enter();
    local = g_snapshot;
    hal::critical_exit();

    local.ctl = ctl;
    return web_status_format(&local, buf, len);
}