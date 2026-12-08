/**
 * @file cmd_handler.h
 * @brief Command handler: decodes frames from the XIAO, keeps the latest
 *        drive command and replies over the link UART.
 *
 * Free functions in the global namespace. No heap, no floats, no `std::`.
 */
#ifndef CMD_HANDLER_H
#define CMD_HANDLER_H

#include <stdbool.h>
#include <stdint.h>

#include "protocol.h"

// ─── Public API ───

/**
 * @brief Initialize the handler: initialize the transport and reset all
 *        state (drive zero, timed out, logging counters cleared).
 * @return uart_if_init()'s result.
 */
bool cmd_handler_init();

/**
 * @brief Drain received frames and dispatch each one, replying once per
 *        frame.
 */
void cmd_handler_poll();

/**
 * @brief Copy the latest stored drive command.
 * @param out Destination for the drive values.
 */
void cmd_handler_get_drive(protocol_drive_t* out);

/**
 * @brief Whether the drive command has timed out (no command for
 *        CONFIG_MOTION_TIMEOUT_MS).
 * @return true when timed out.
 */
bool cmd_handler_is_timed_out();

/**
 * @brief Map a gimbal command to a servo angle.
 * @param gimbal Gimbal command, PROTOCOL_DRIVE_MIN..PROTOCOL_DRIVE_MAX.
 * @return Servo angle in degrees.
 */
uint8_t cmd_handler_gimbal_angle(int16_t gimbal);

#endif // CMD_HANDLER_H
