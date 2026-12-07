/**
 * @file test_mock_hal.h
 * @brief Mock controls for the host unit tests.
 *
 * `obsidian::hal` is implemented by `test/test_mock_hal.cpp` in the host test
 * build; this header exposes the controls the tests use to drive and inspect
 * the mock hardware. All state is static — no heap.
 */
#ifndef TEST_MOCK_HAL_H
#define TEST_MOCK_HAL_H

#include <stddef.h>
#include <stdint.h>

#include "hal/hal.h"

namespace obsidian {
namespace hal {
namespace mock {

/** @brief One recorded gpio_write: a pin and the level written. */
struct GpioWrite {
    uint8_t pin; ///< Pin number written
    bool level;  ///< Level written (true = high)
};

/**
 * @brief Reset all mock state: clock 0, pins input/low, ADC 0, buffers and
 *        write history empty.
 */
void reset();

/**
 * @brief Set the mock clock.
 * @param ms New value of now_ms().
 */
void set_now_ms(uint32_t ms);

/**
 * @brief Advance the mock clock.
 * @param ms Milliseconds to add to now_ms().
 */
void advance_ms(uint32_t ms);

/**
 * @brief Direction last set for a pin with gpio_init().
 * @param pin Pin number.
 * @return The pin's recorded direction.
 */
PinDir gpio_dir(uint8_t pin);

/**
 * @brief Set a pin's level as if read from the outside world.
 * @param pin   Pin number.
 * @param level true for high, false for low.
 */
void gpio_inject(uint8_t pin, bool level);

/**
 * @brief Number of gpio_write() calls recorded since reset.
 * @return History length (0..64).
 */
size_t gpio_history_len();

/**
 * @brief One recorded gpio_write, oldest first.
 * @param index History index, 0..gpio_history_len()-1.
 * @return The recorded pin and level.
 */
GpioWrite gpio_history(size_t index);

/**
 * @brief Set the value adc_read() returns for a channel.
 * @param channel ADC channel (0-based).
 * @param value   10-bit value to return.
 */
void adc_inject(uint8_t channel, uint16_t value);

/**
 * @brief Baud rate last passed to uart_init().
 * @return The recorded baud rate.
 */
uint32_t uart_baud();

/**
 * @brief Fill the UART RX buffer; uart_read() returns these bytes in order.
 * @param data Bytes to make available.
 * @param len  Number of bytes.
 */
void uart_inject_rx(const uint8_t* data, size_t len);

/**
 * @brief Number of bytes captured from uart_write().
 * @return TX capture length.
 */
size_t uart_tx_len();

/**
 * @brief Bytes captured from uart_write(), oldest first.
 * @return Pointer to the TX capture buffer.
 */
const uint8_t* uart_tx_data();

/**
 * @brief Empty the UART TX capture buffer.
 */
void uart_tx_clear();

/**
 * @brief Number of bytes passed to log_write() since reset.
 * @return Log capture length.
 */
size_t log_len();

/**
 * @brief Bytes passed to log_write(), oldest first.
 * @return Pointer to the log capture buffer.
 */
const uint8_t* log_data();

/**
 * @brief Empty the log capture buffer.
 */
void log_clear();

} // namespace mock
} // namespace hal
} // namespace obsidian

#endif // TEST_MOCK_HAL_H
