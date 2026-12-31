/**
 * @file web_ctl.cpp
 * @brief Web control state: controller slot, command storage and events
 *        (design D3).
 *
 * The server's task calls the callbacks; only the main loop calls
 * `web_ctl_poll`. None of the callbacks logs or calls `link_mgr`.
 */

#include "web_ctl.h"

#include "hal/hal.h"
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
    // TODO(add-web-control 2.2)
    (void)now_ms;
}