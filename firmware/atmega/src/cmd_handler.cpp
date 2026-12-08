/**
 * @file cmd_handler.cpp
 * @brief Command handler: decodes frames from the XIAO, keeps the latest
 *        drive command and replies over the link UART.
 *
 * All hardware access goes through obsidian::hal so this module links against
 * the mock in the host unit tests. No heap, no floats, no std::.
 */
#include "cmd_handler.h"

#include <string.h>

#include "config.h"
#include "hal/hal.h"
#include "motor.h"
#include "uart_if.h"
#include "utils/utils.h"

using namespace obsidian;

// ─── Module state ───

static protocol_drive_t g_drive = {0, 0, 0, 0}; ///< Latest valid drive command
static bool g_timed_out = true;                 ///< Drive command timed out
static uint32_t g_last_cmd_ms = 0;              ///< Time of the last accepted command
static bool g_cmd_logged = false;               ///< A command line was logged since init
static uint32_t g_last_log_ms = 0;              ///< Time of the last command line logged

// ─── Helpers ───

static void log_byte(uint8_t b) {
    hal::log_write(&b, 1);
}

/**
 * @brief Write one byte to the debug log port as two upper-case hex digits.
 * @param value Byte to format.
 */
static void log_hex2(uint8_t value) {
    static const char kDigits[] = "0123456789ABCDEF";
    log_byte((uint8_t)kDigits[(value >> 4) & 0x0FU]);
    log_byte((uint8_t)kDigits[value & 0x0FU]);
}

/**
 * @brief Log a received command line: `cmd XX\r\n`.
 * @param cmd Command ID of the frame.
 */
static void log_cmd(uint8_t cmd) {
    static const uint8_t head[] = {'c', 'm', 'd', ' '};
    static const uint8_t tail[] = {'\r', '\n'};
    hal::log_write(head, sizeof(head));
    log_hex2(cmd);
    hal::log_write(tail, sizeof(tail));
}

/**
 * @brief Log a sent ACK line: `ack XX YY\r\n`.
 * @param cmd    Command ID the ACK answers.
 * @param status Status byte of the ACK.
 */
static void log_ack(uint8_t cmd, uint8_t status) {
    static const uint8_t head[] = {'a', 'c', 'k', ' '};
    static const uint8_t mid[] = {' '};
    static const uint8_t tail[] = {'\r', '\n'};
    hal::log_write(head, sizeof(head));
    log_hex2(cmd);
    hal::log_write(mid, sizeof(mid));
    log_hex2(status);
    hal::log_write(tail, sizeof(tail));
}

/**
 * @brief Log the motion-timeout transition: `motion timeout\r\n`.
 */
static void log_motion_timeout() {
    utils::log_println_P(PSTR("motion timeout"));
}

static bool drive_in_range(const protocol_drive_t* d) {
    return d->thrust >= PROTOCOL_DRIVE_MIN && d->thrust <= PROTOCOL_DRIVE_MAX &&
           d->strafe >= PROTOCOL_DRIVE_MIN && d->strafe <= PROTOCOL_DRIVE_MAX &&
           d->yaw >= PROTOCOL_DRIVE_MIN && d->yaw <= PROTOCOL_DRIVE_MAX &&
           d->gimbal >= PROTOCOL_DRIVE_MIN && d->gimbal <= PROTOCOL_DRIVE_MAX;
}

static void send_ack(uint8_t cmd, uint8_t status) {
    const uint8_t payload[PROTOCOL_LEN_ACK] = {cmd, status};
    uart_if_send(PROTOCOL_CMD_ACK, payload, sizeof(payload));
    log_ack(cmd, status);
}

// ─── Public API ───

bool cmd_handler_init() {
    memset(&g_drive, 0, sizeof(g_drive));
    g_timed_out = true;
    g_last_cmd_ms = hal::now_ms();
    g_cmd_logged = false;
    g_last_log_ms = 0;
    return uart_if_init();
}

void cmd_handler_poll() {
    uart_frame_t frame;
    while (uart_if_receive(&frame)) {
        // Rate-limited command line, before the frame is dispatched.
        const uint32_t now = hal::now_ms();
        if (!g_cmd_logged || now - g_last_log_ms >= CONFIG_CMD_LOG_INTERVAL_MS) {
            log_cmd(frame.cmd);
            g_cmd_logged = true;
            g_last_log_ms = now;
        }

        switch (frame.cmd) {
            case PROTOCOL_CMD_HELLO:
                if (frame.len == PROTOCOL_LEN_HELLO) {
                    const uint8_t status = (frame.payload[0] == PROTOCOL_VERSION)
                                               ? PROTOCOL_STATUS_OK
                                               : PROTOCOL_STATUS_VERSION_MISMATCH;
                    const uint8_t payload[PROTOCOL_LEN_HELLO_ACK] = {PROTOCOL_VERSION, status};
                    uart_if_send(PROTOCOL_CMD_HELLO_ACK, payload, sizeof(payload));
                } else {
                    send_ack(frame.cmd, PROTOCOL_STATUS_RANGE_ERROR);
                }
                break;

            case PROTOCOL_CMD_DRIVE:
                if (frame.len == PROTOCOL_LEN_DRIVE) {
                    protocol_drive_t decoded;
                    protocol_decode_drive(frame.payload, &decoded);
                    if (drive_in_range(&decoded)) {
                        g_drive = decoded;
                        g_last_cmd_ms = hal::now_ms();
                        g_timed_out = false;
                        send_ack(frame.cmd, PROTOCOL_STATUS_OK);
                    } else {
                        send_ack(frame.cmd, PROTOCOL_STATUS_RANGE_ERROR);
                    }
                } else {
                    send_ack(frame.cmd, PROTOCOL_STATUS_RANGE_ERROR);
                }
                break;

            case PROTOCOL_CMD_STOP:
                if (frame.len == PROTOCOL_LEN_STOP) {
                    memset(&g_drive, 0, sizeof(g_drive));
                    motor_stop();
                    g_last_cmd_ms = hal::now_ms();
                    g_timed_out = false;
                    send_ack(frame.cmd, PROTOCOL_STATUS_OK);
                } else {
                    send_ack(frame.cmd, PROTOCOL_STATUS_RANGE_ERROR);
                }
                break;

            default:
                send_ack(frame.cmd, PROTOCOL_STATUS_UNKNOWN_COMMAND);
                break;
        }
    }

    // Motion-timeout failsafe, once per transition into the timed-out state.
    const uint32_t now = hal::now_ms();
    if (!g_timed_out && now - g_last_cmd_ms >= CONFIG_MOTION_TIMEOUT_MS) {
        memset(&g_drive, 0, sizeof(g_drive));
        motor_stop();
        g_timed_out = true;
        log_motion_timeout();
    }
}

void cmd_handler_get_drive(protocol_drive_t* out) {
    *out = g_drive;
}

bool cmd_handler_is_timed_out() {
    return g_timed_out;
}

uint8_t cmd_handler_gimbal_angle(int16_t gimbal) {
    return (uint8_t)(90 + (int32_t)gimbal * 90 / 1000);
}
