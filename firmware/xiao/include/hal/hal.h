/**
 * @file hal.h
 * @brief Hardware abstraction layer for the XIAO ESP32-S3 firmware.
 *
 * The interface the rest of the firmware codes against. The real
 * implementation lives in src/hal/hal.cpp behind `#ifdef ESP_PLATFORM`;
 * host tests link a mock instead. This header must never include
 * ESP-IDF headers (design D8).
 */

#ifndef HAL_HAL_H
#define HAL_HAL_H

#include <stddef.h>
#include <stdint.h>

namespace obsidian::hal {

// ─── Time ───

/**
 * @brief Milliseconds since boot.
 * @return Monotonic time in milliseconds, wrapping after ~49.7 days.
 */
uint32_t now_ms();

/**
 * @brief Block the calling task for at least the given time.
 *
 * Yields to the scheduler for at least one tick even when `ms` rounds
 * to zero. Only for use in main.cpp; modules must never block.
 *
 * @param ms Minimum time to wait, in milliseconds.
 */
void delay_ms(uint32_t ms);

// ─── Logging ───

/**
 * @brief Write raw bytes to the USB-Serial-JTAG console.
 *
 * Blocking is acceptable here; the console is not on the hot path.
 *
 * @param data Bytes to write.
 * @param len  Number of bytes in `data`.
 */
void log_write(const uint8_t* data, size_t len);

// ─── UART link (to the ATmega) ───

/**
 * @brief Initialise the link UART (CONFIG_UART_PORT) at the given baud.
 *
 * Configures 8N1 with no flow control and installs the driver with
 * the CONFIG_UART_RX_BUF_SIZE / CONFIG_UART_TX_BUF_SIZE ring buffers.
 *
 * @param baud Line speed in bits per second (e.g. CONFIG_UART_BAUD).
 * @return true on success; false if the driver rejected the setup.
 */
bool uart_init(uint32_t baud);

/**
 * @brief Queue bytes for transmission on the link UART.
 *
 * Never waits: writes at most the free space in the TX ring buffer and
 * returns immediately.
 *
 * @param data Bytes to send.
 * @param len  Number of bytes in `data`.
 * @return Number of bytes accepted into the TX buffer; 0 on failure.
 */
size_t uart_write(const uint8_t* data, size_t len);

/**
 * @brief Read up to `len` bytes from the link UART RX buffer.
 *
 * @param buf        Destination buffer.
 * @param len        Maximum number of bytes to read.
 * @param timeout_ms Milliseconds to wait for data; 0 means never block
 *                   (return whatever is already buffered).
 * @return Number of bytes read; 0 on timeout or failure.
 */
size_t uart_read(uint8_t* buf, size_t len, uint32_t timeout_ms);

// ─── Critical section ───

/**
 * @brief Enter the shared critical section (any task).
 *
 * Disables scheduling so the caller can update shared data atomically.
 * Holders copy plain data only: no logging, no waiting, no calls into
 * other modules or ESP-IDF. Must be paired with `critical_exit()`.
 */
void critical_enter();

/**
 * @brief Leave the shared critical section.
 *
 * One exit per enter. Re-enables scheduling.
 */
void critical_exit();

} // namespace obsidian::hal

#endif // HAL_HAL_H