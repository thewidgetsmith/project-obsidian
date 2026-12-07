/**
 * @file hal.h
 * @brief Hardware abstraction layer for the ATmega328P motor controller.
 *
 * All hardware access goes through `obsidian::hal` so modules compile in the
 * host unit tests (`-DUNIT_TEST`, mocks in `test/test_mock_hal.cpp`). The real
 * Arduino implementation lives in `src/hal/hal.cpp`.
 */
#ifndef HAL_H
#define HAL_H

#include <stddef.h>
#include <stdint.h>

namespace obsidian {
namespace hal {

/** @brief GPIO direction. */
enum class PinDir : uint8_t {
    Input,  ///< Input (default)
    Output, ///< Output
};

/**
 * @brief Milliseconds since boot.
 * @return Elapsed time in milliseconds.
 */
uint32_t now_ms();

/**
 * @brief Block for the given number of milliseconds.
 * @param ms Time to wait.
 */
void delay_ms(uint32_t ms);

/**
 * @brief Configure a pin's direction.
 * @param pin Pin number.
 * @param dir Input or output.
 */
void gpio_init(uint8_t pin, PinDir dir);

/**
 * @brief Drive a digital pin high or low.
 * @param pin   Pin number.
 * @param level true for high, false for low.
 */
void gpio_write(uint8_t pin, bool level);

/**
 * @brief Read a digital pin.
 * @param pin Pin number.
 * @return true when high.
 */
bool gpio_read(uint8_t pin);

/**
 * @brief Read an analog channel.
 * @param channel ADC channel (0-based).
 * @return 10-bit value, 0..1023.
 */
uint16_t adc_read(uint8_t channel);

/**
 * @brief Initialize the link UART.
 * @param baud Baud rate.
 */
void uart_init(uint32_t baud);

/**
 * @brief Write bytes to the link UART.
 * @param data Bytes to send.
 * @param len  Number of bytes.
 * @return Number of bytes written.
 */
size_t uart_write(const uint8_t* data, size_t len);

/**
 * @brief Read up to `len` bytes from the link UART.
 * @param buf        Destination buffer.
 * @param len        Maximum bytes to read.
 * @param timeout_ms Stop after this many milliseconds; 0 means never block.
 * @return Number of bytes read.
 */
size_t uart_read(uint8_t* buf, size_t len, uint32_t timeout_ms);

/**
 * @brief Initialize the debug log port.
 * @param baud Baud rate.
 */
void log_init(uint32_t baud);

/**
 * @brief Write bytes to the debug log port (blocking).
 * @param data Bytes to send.
 * @param len  Number of bytes.
 */
void log_write(const uint8_t* data, size_t len);

} // namespace hal
} // namespace obsidian

#endif // HAL_H