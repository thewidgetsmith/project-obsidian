/**
 * @file web_ctl.cpp
 * @brief Web control state: controller slot, command storage and events
 *        (design D3).
 *
 * The server's task calls the callbacks; only the main loop calls
 * `web_ctl_poll`. None of the callbacks logs or calls `link_mgr`.
 */

#include "web_ctl.h"

#include "config.h"
#include "hal/hal.h"
#include "link_mgr.h"
#include "utils/utils.h"
#include "web_cmd.h"

using namespace obsidian;

// ─── Module state ───

namespace {

int g_fd = -1;                   ///< Socket holding the controller slot, -1 when none
uint32_t g_last_cmd_ms = 0;      ///< Time of the last valid command
bool g_timed_out = false;        ///< Timeout already reported for the current session
bool g_have_cmd = false;         ///< A command is waiting to be applied
web_cmd_t g_cmd;                 ///< The waiting command
bool g_evt_connected = false;    ///< A client was granted the slot
bool g_evt_disconnected = false; ///< The slot's client closed
uint8_t g_evt_refused = 0;       ///< Refused opens since the last poll (saturates at 255)
uint16_t g_unknown = 0;          ///< Unknown-verb frames (saturates at 0xFFFF)
uint16_t g_bad = 0;              ///< Malformed frames (saturates at 0xFFFF)

/**
 * @brief Apply one parsed command to the link manager.
 * @param cmd The command to apply.
 */
void apply_command(const web_cmd_t& cmd) {
    switch (cmd.id) {
        case WEB_CMD_DRIVE:
            if (link_mgr_is_up()) {
                link_mgr_set_drive(
                    static_cast<int16_t>(cmd.args[0]), static_cast<int16_t>(cmd.args[1]),
                    static_cast<int16_t>(cmd.args[2]), static_cast<int16_t>(cmd.args[3]));
            } else {
                link_mgr_set_drive(0, 0, 0, 0);
            }
            break;
        case WEB_CMD_STOP:
            link_mgr_send_stop();
            break;
        case WEB_CMD_COUNT:
        default:
            break;
    }
}

} // namespace

// ─── Public API ───

void web_ctl_init() {
    hal::critical_enter();
    g_fd = -1;
    g_last_cmd_ms = 0;
    g_timed_out = false;
    g_have_cmd = false;
    g_cmd = web_cmd_t{};
    g_evt_connected = false;
    g_evt_disconnected = false;
    g_evt_refused = 0;
    g_unknown = 0;
    g_bad = 0;
    hal::critical_exit();
}

bool web_ctl_on_open(int fd, uint32_t now_ms) {
    hal::critical_enter();
    if (g_fd >= 0) {
        if (g_evt_refused < 255) {
            g_evt_refused++;
        }
        hal::critical_exit();
        return false;
    }
    g_fd = fd;
    g_last_cmd_ms = now_ms;
    g_timed_out = false;
    g_have_cmd = false;
    g_evt_connected = true;
    hal::critical_exit();
    return true;
}

void web_ctl_on_frame(int fd, const char* text, size_t len, uint32_t now_ms) {
    // Parse before entering the critical section: the parser only touches
    // its own locals.
    web_cmd_t local{};
    const web_cmd_result_t result = web_cmd_parse(text, len, &local);

    hal::critical_enter();
    if (fd != g_fd) {
        hal::critical_exit();
        return;
    }
    switch (result) {
        case WEB_CMD_OK:
            g_cmd = local;
            g_have_cmd = true;
            g_last_cmd_ms = now_ms;
            g_timed_out = false;
            break;
        case WEB_CMD_UNKNOWN:
            if (g_unknown < 0xFFFF) {
                g_unknown++;
            }
            break;
        case WEB_CMD_BAD:
            if (g_bad < 0xFFFF) {
                g_bad++;
            }
            break;
        default:
            break;
    }
    hal::critical_exit();
}

void web_ctl_on_close(int fd) {
    hal::critical_enter();
    if (fd == g_fd) {
        g_fd = -1;
        g_have_cmd = false;
        g_evt_disconnected = true;
    }
    hal::critical_exit();
}

int web_ctl_controller_fd() {
    hal::critical_enter();
    const int fd = g_fd;
    hal::critical_exit();
    return fd;
}

uint16_t web_ctl_unknown_count() {
    hal::critical_enter();
    const uint16_t count = g_unknown;
    hal::critical_exit();
    return count;
}

uint16_t web_ctl_bad_count() {
    hal::critical_enter();
    const uint16_t count = g_bad;
    hal::critical_exit();
    return count;
}

void web_ctl_poll(uint32_t now_ms) {
    // ─── Step 1: critical section ───
    hal::critical_enter();
    const bool disconnected = g_evt_disconnected;
    const bool connected = g_evt_connected;
    const uint8_t refused = g_evt_refused;
    const bool have_cmd = g_have_cmd;
    const web_cmd_t cmd = g_cmd;

    g_evt_disconnected = false;
    g_evt_connected = false;
    g_evt_refused = 0;
    g_have_cmd = false;
    g_cmd = web_cmd_t{};

    bool timeout = false;
    if (g_fd >= 0 && !g_timed_out &&
        static_cast<int32_t>(now_ms - g_last_cmd_ms) >= CONFIG_WEB_CONTROL_TIMEOUT_MS) {
        g_timed_out = true;
        timeout = true;
    }
    hal::critical_exit();

    // ─── Step 2: act on events ───
    if (disconnected) {
        utils::log_println("web: controller disconnected");
        link_mgr_send_stop();
    }
    if (connected) {
        utils::log_println("web: controller connected");
    }
    for (uint8_t i = 0; i < refused; i++) {
        utils::log_println("web: client refused");
    }
    if (timeout) {
        utils::log_println("web: control timeout");
        link_mgr_send_stop();
    }
    if (have_cmd) {
        apply_command(cmd);
    }
}