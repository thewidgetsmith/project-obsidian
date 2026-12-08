/**
 * @file app.h
 * @brief Application boot sequence and main-loop pass for the ATmega328P
 *        motor controller.
 *
 * Free functions in the global namespace. No heap, no floats, no `std::`.
 */
#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Run the boot sequence.
 *
 * Order: motor safe state first, then the log and link UARTs, then the
 * telemetry and cmd_handler modules, then the summary line.
 *
 * @return true when every module init returned true.
 */
bool app_init();

/**
 * @brief One main-loop pass: cmd_handler_poll(); telemetry_poll(); never waits.
 */
void app_loop_once();

/**
 * @brief Log the boot summary line.
 *
 * Streams from flash — no RAM line buffer for the whole line.
 *
 * @param failures Number of subsystems that failed to initialize.
 */
void app_log_summary(uint8_t failures);

#endif // APP_H