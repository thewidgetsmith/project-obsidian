/**
 * @file app.h
 * @brief Application boot sequence and main loop for the XIAO firmware.
 */

#ifndef APP_H
#define APP_H

#include <stddef.h>
#include <stdint.h>

// ─── Lifecycle ───

/**
 * @brief Run the boot sequence: initialise every module and log a summary.
 * @return true when every module init returned true.
 */
bool app_init();

/**
 * @brief Service every module once. Never waits.
 */
void app_loop_once();

// ─── Summary ───

/**
 * @brief Format the boot summary line into a buffer.
 * @param failures Number of failed module inits.
 * @param buf      Output buffer for the NUL-terminated line.
 * @param len      Size of `buf` in bytes.
 * @return Length of the line in bytes without the NUL, or 0 if it does
 *         not fit (in which case `buf` is set to "").
 */
size_t app_format_summary(uint8_t failures, char* buf, size_t len);

#endif // APP_H