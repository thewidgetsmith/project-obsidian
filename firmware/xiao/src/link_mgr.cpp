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
uint8_t g_peer_version = 0;                 ///< Version byte of the last HELLO_ACK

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

/**
 * @brief Build and log one telemetry line:
 *        `telemetry <count> <voltage_mv> <current_ma> <flags>` (design D2 step 5).
 */
void log_telemetry_line() {
    char line[48];
    size_t len = 0;
    memcpy(&line[len], "telemetry ", 10);
    len += 10;
    len += utils::format_u32(g_telemetry_count, &line[len], sizeof(line) - len);
    line[len++] = ' ';
    len += utils::format_u32(g_battery.voltage_mv, &line[len], sizeof(line) - len);
    line[len++] = ' ';
    if (g_battery.current_ma < 0) {
        line[len++] = '-';
        len += utils::format_u32((uint32_t)(-(int32_t)g_battery.current_ma), &line[len],
                                 sizeof(line) - len);
    } else {
        len += utils::format_u32((uint32_t)g_battery.current_ma, &line[len], sizeof(line) - len);
    }
    line[len++] = ' ';
    char hex[11];
    utils::format_hex(g_battery.flags, hex);
    memcpy(&line[len], hex, 10);
    len += 10;
    line[len] = '\0';
    utils::log_println(line);
}

/**
 * @brief Drain received frames and update the link state (design D2 step 1).
 * @param now Current time in milliseconds.
 */
void process_received_frames(uint32_t now) {
    uart_frame_t frame = {};
    while (uart_if_receive(&frame)) {
        if (frame.cmd < PROTOCOL_UPLINK_FIRST) {
            continue; // Downlink IDs are ignored.
        }
        if (frame.cmd == PROTOCOL_CMD_HELLO_ACK && frame.len == PROTOCOL_LEN_HELLO_ACK) {
            g_peer_version = frame.payload[0];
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
            g_telemetry_count++;
            if (g_telemetry_count == 1) {
                g_last_telemetry_log_ms = now; // First frame since init.
            }
            g_have_battery = true;
        }
    }
}

/**
 * @brief Update the link status and log any transition (design D2 step 2).
 * @param now Current time in milliseconds.
 */
void update_link_status(uint32_t now) {
    g_up = !g_mismatch && g_rx_seen && ((now - g_last_rx_ms) < CONFIG_LINK_WATCHDOG_MS);
    link_status_t new_status = LINK_DOWN;
    if (g_mismatch) {
        new_status = LINK_MISMATCH;
    } else if (g_up) {
        new_status = LINK_UP;
    }
    log_status_change(new_status);
}

/**
 * @brief Send HELLO if the link is down and retry is due (design D2 step 3).
 * @param now Current time in milliseconds.
 */
void send_hello_if_needed(uint32_t now) {
    if (!g_up && (!g_hello_sent || ((now - g_last_hello_ms) >= CONFIG_LINK_HELLO_RETRY_MS))) {
        const uint8_t version = PROTOCOL_VERSION;
        uart_if_send(PROTOCOL_CMD_HELLO, &version, PROTOCOL_LEN_HELLO);
        g_hello_sent = true;
        g_last_hello_ms = now;
    }
}

/**
 * @brief Send a DRIVE tick at the control rate (design D2 step 4).
 * @param now Current time in milliseconds.
 */
void send_drive_tick(uint32_t now) {
    if (!g_tick_sent || ((now - g_last_tick_ms) >= CONFIG_LINK_CONTROL_TICK_MS)) {
        uint8_t payload[PROTOCOL_LEN_DRIVE];
        protocol_encode_drive(&g_drive, payload);
        uart_if_send(PROTOCOL_CMD_DRIVE, payload, PROTOCOL_LEN_DRIVE);
        g_tick_sent = true;
        g_last_tick_ms = now;
    }
}

/**
 * @brief Log one telemetry line per CONFIG_LINK_TELEMETRY_LOG_MS (design D2 step 5).
 * @param now Current time in milliseconds.
 */
void log_telemetry_if_needed(uint32_t now) {
    if (g_have_battery && ((now - g_last_telemetry_log_ms) >= CONFIG_LINK_TELEMETRY_LOG_MS)) {
        log_telemetry_line();
        g_telemetry_count = 0;
        g_last_telemetry_log_ms = now;
    }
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
    g_peer_version = 0;
    return uart_if_init();
}

void link_mgr_poll() {
    const uint32_t now = hal::now_ms();

    process_received_frames(now);
    update_link_status(now);
    send_hello_if_needed(now);
    send_drive_tick(now);
    log_telemetry_if_needed(now);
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

void link_mgr_get_state(link_state_t* out) {
    link_reason_t reason = LINK_REASON_NO_REPLY;
    if (!g_up && g_mismatch) {
        reason = LINK_REASON_VERSION_MISMATCH;
    } else if (g_up) {
        reason = LINK_REASON_NONE;
    }
    out->up = g_up;
    out->reason = reason;
    out->ever_rx = g_rx_seen;
    out->ms_since_uplink = g_rx_seen ? hal::now_ms() - g_last_rx_ms : 0;
    out->peer_version = g_peer_version;
}