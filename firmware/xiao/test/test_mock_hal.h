/**
 * @file test_mock_hal.h
 * @brief Test-only controls for the mock HAL (design D3).
 *
 * Lives in `test/` per the layout doc. Implemented in
 * `test/test_mock_hal.cpp` together with the mock `obsidian::hal`
 * functions that replace the real HAL at link time.
 */

#ifndef TEST_MOCK_HAL_H
#define TEST_MOCK_HAL_H

#include <stddef.h>
#include <stdint.h>

namespace obsidian::hal::mock {

// ─── Clock ───

/**
 * @brief Reset all mock state: clock to 0, all buffers empty, baud 0.
 */
void reset();

/**
 * @brief Set the mock clock.
 * @param ms New value returned by `hal::now_ms()`.
 */
void set_now_ms(uint32_t ms);

/**
 * @brief Advance the mock clock.
 * @param ms Milliseconds to add to the clock.
 */
void advance_ms(uint32_t ms);

// ─── UART ───

/**
 * @brief Baud passed to the last `uart_init()` call.
 * @return Last recorded baud, or 0 if `uart_init()` was never called.
 */
uint32_t uart_baud();

/**
 * @brief Inject bytes into the mock RX buffer for `uart_read()` to return.
 * @param data Bytes to inject.
 * @param len  Number of bytes in `data`.
 */
void uart_inject_rx(const uint8_t* data, size_t len);

/**
 * @brief Number of bytes captured by `uart_write()` since the last clear.
 * @return Byte count in the TX capture buffer.
 */
size_t uart_tx_len();

/**
 * @brief Contents of the TX capture buffer.
 * @return Pointer to the captured bytes; valid until the next write or clear.
 */
const uint8_t* uart_tx_data();

/**
 * @brief Empty the TX capture buffer.
 */
void uart_tx_clear();

// ─── Log ───

/**
 * @brief Number of bytes passed to `log_write()` since the last clear.
 * @return Byte count in the log capture buffer.
 */
size_t log_len();

/**
 * @brief Contents of the log capture buffer.
 * @return Pointer to the captured bytes; valid until the next write or clear.
 */
const uint8_t* log_data();

/**
 * @brief Empty the log capture buffer.
 */
void log_clear();

// ─── Critical section ───

/**
 * @brief Current nesting depth of the mock critical section.
 * @return Depth; 0 when not inside a critical section.
 */
uint16_t critical_depth();

/**
 * @brief Number of `critical_enter()` calls since the last reset().
 * @return Entry count.
 */
uint32_t critical_enter_count();

} // namespace obsidian::hal::mock

#endif // TEST_MOCK_HAL_H