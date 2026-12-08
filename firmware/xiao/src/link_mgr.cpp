/**
 * @file link_mgr.cpp
 * @brief Link manager: keeps the UART link to the ATmega alive and tracks its
 *        state (design D2).
 *
 * All hardware access goes through obsidian::hal and the uart_if transport, so
 * this module links against the mock in the host unit tests.
 */
#include "link_mgr.h"

#include <cstring>

#include "config.h"
#include "hal/hal.h"
#include "uart_if.h"
#include "utils/utils.h"

using namespace obsidian;

// ─── Module state ───

namespace {

/** @brief Link status; starts DOWN and only changes on a transition. */
enum link_status_t {
    LINK_DOWN,     ///< No recent uplink activity, or a version mismatch
    LINK_UP,       ///< The ATmega answered within CONFIG_LINK_WATCHDOG_MS
    LINK_MISMATCH, ///< The ATmega rejected our protocol version
};

protocol_drive_t g_drive = {0, 0, 0, 0};    ///< Drive command sent by DRIVE ticks
bool g_up = false;                          ///< Link considered up
bool g_mismatch = false;                    ///< Version mismatch reported by HELLO_ACK
bool g_rx_seen = false;                     ///< Any uplink frame received since init
uint32_t g_last_rx_ms = 0;                  ///< Time of the last uplink activity
bool g_hello_sent = false;                  ///< A HELLO has been sent since init
uint32_t g_last_hello_ms = 0;               ///< Time of the last HELLO
bool g_tick_sent = false;                   ///< A DRIVE tick has been sent since init
uint32_t g_last_tick_ms = 0;                ///< Time of the last DRIVE tick
bool g_have_battery = false;                ///< A TELEMETRY frame was received
protocol_telemetry_t g_battery = {0, 0, 0}; ///< Last received telemetry
uint16_t g_telemetry_count = 0;             ///< Telemetry frames since the last log line
uint32_t g_last_telemetry_log_ms = 0;       ///< Time of the last telemetry log line
link_status_t g_status = LINK_DOWN;         ///< Current link status

/**
 * @brief Log a status transition line when the status changed.
 * @param new_status Status computed for this poll.
 */
void log_status_change(link_status_t new_status) {
    if (new_status == g_status) {
        return;
    }
    switch (new_status) {
        case LINK_UP:
            utils::log_println("link up");
            break;
        case LINK_MISMATCH:
            utils::log_println("link version mismatch");
            break;
        case LINK_DOWN:
        default:
            utils::log_println("link down");
            break;
    }
    g_status = new_status;
}

} // namespace

// ─── Public API ───

bool link_mgr_init() {
    memset(&g_drive, 0, sizeof(g_drive));
    g_up = false;
    g_mismatch = false;
    g_rx_seen = false;
    g_last_rx_ms = 0;
    g_hello_sent = false;
    g_last_hello_ms = 0;
    g_tick_sent = false;
    g_last_tick_ms = 0;
    g_have_battery = false;
    memset(&g_battery, 0, sizeof(g_battery));
    g_telemetry_count = 0;
    g_last_telemetry_log_ms = 0;
    g_status = LINK_DOWN;
    return uart_if_init();
}

void link_mgr_poll() {
    const uint32_t now = hal::now_ms();

    // Step 1: drain received frames; uplink frames are activity.
    uart_frame_t frame = {};
    while (uart_if_receive(&frame)) {
        if (frame.cmd < PROTOCOL_UPLINK_FIRST) {
            continue; // Downlink IDs are ignored.
        }
        if (frame.cmd == PROTOCOL_CMD_HELLO_ACK && frame.len == PROTOCOL_LEN_HELLO_ACK) {
            if (frame.payload[1] == PROTOCOL_STATUS_VERSION_MISMATCH) {
                g_mismatch = true; // Not activity.
                continue;
            }
            if (frame.payload[1] == PROTOCOL_STATUS_OK) {
                g_mismatch = false;
            }
        }
        g_rx_seen = true;
        g_last_rx_ms = now;
        if (frame.cmd == PROTOCOL_CMD_TELEMETRY && frame.len == PROTOCOL_LEN_TELEMETRY) {
            protocol_decode_telemetry(frame.payload, &g_battery);
            g_have_battery = true;
        }
    }

    // Step 2: link status from uplink activity.
    g_up = !g_mismatch && g_rx_seen && ((now - g_last_rx_ms) < CONFIG_LINK_WATCHDOG_MS);
    link_status_t new_status = LINK_DOWN;
    if (g_mismatch) {
        new_status = LINK_MISMATCH;
    } else if (g_up) {
        new_status = LINK_UP;
    }
    log_status_change(new_status);

    // Step 3: retry HELLO while the link is down.
    if (!g_up && (!g_hello_sent || ((now - g_last_hello_ms) >= CONFIG_LINK_HELLO_RETRY_MS))) {
        const uint8_t version = PROTOCOL_VERSION;
        uart_if_send(PROTOCOL_CMD_HELLO, &version, PROTOCOL_LEN_HELLO);
        g_hello_sent = true;
        g_last_hello_ms = now;
    }

    // Step 4: DRIVE tick at the control rate.
    if (!g_tick_sent || ((now - g_last_tick_ms) >= CONFIG_LINK_CONTROL_TICK_MS)) {
        uint8_t payload[PROTOCOL_LEN_DRIVE];
        protocol_encode_drive(&g_drive, payload);
        uart_if_send(PROTOCOL_CMD_DRIVE, payload, PROTOCOL_LEN_DRIVE);
        g_tick_sent = true;
        g_last_tick_ms = now;
    }
}

void link_mgr_set_drive(int16_t thrust, int16_t strafe, int16_t yaw, int16_t gimbal) {
    g_drive.thrust = (int16_t)utils::clamp_i32(thrust, PROTOCOL_DRIVE_MIN, PROTOCOL_DRIVE_MAX);
    g_drive.strafe = (int16_t)utils::clamp_i32(strafe, PROTOCOL_DRIVE_MIN, PROTOCOL_DRIVE_MAX);
    g_drive.yaw = (int16_t)utils::clamp_i32(yaw, PROTOCOL_DRIVE_MIN, PROTOCOL_DRIVE_MAX);
    g_drive.gimbal = (int16_t)utils::clamp_i32(gimbal, PROTOCOL_DRIVE_MIN, PROTOCOL_DRIVE_MAX);
}

void link_mgr_send_stop() {
    uart_if_send(PROTOCOL_CMD_STOP, nullptr, PROTOCOL_LEN_STOP);
    memset(&g_drive, 0, sizeof(g_drive));
}

bool link_mgr_is_up() {
    return g_up;
}

bool link_mgr_get_battery(link_battery_t* out) {
    if (!g_have_battery) {
        return false;
    }
    out->voltage_mv = g_battery.voltage_mv;
    out->current_ma = g_battery.current_ma;
    out->flags = g_battery.flags;
    out->stale = !g_up;
    return true;
}