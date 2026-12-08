/**
 * @file test_mock_hal.cpp
 * @brief Mock implementation of obsidian::hal for the host unit tests.
 *
 * Replaces src/hal/hal.cpp in the test build: every obsidian::hal function is
 * defined here over static storage (20 pins, 8 ADC channels, 128-byte RX/TX/
 * log buffers, 64-entry write history). No heap, no floats.
 */
#include "test_mock_hal.h"

#include <string.h>

namespace obsidian {
namespace hal {

namespace {

constexpr uint8_t kPinCount = 20;
constexpr uint8_t kAdcChannels = 8;
constexpr size_t kBufferSize = 128;
constexpr size_t kHistoryCapacity = 64;

uint32_t g_now_ms = 0;
PinDir g_pin_dir[kPinCount];
bool g_pin_level[kPinCount];
uint16_t g_adc[kAdcChannels];

uint32_t g_uart_baud = 0;
uint8_t g_rx[kBufferSize];
size_t g_rx_len = 0;
size_t g_rx_pos = 0;
uint8_t g_tx[kBufferSize];
size_t g_tx_len = 0;

uint8_t g_log[kBufferSize];
size_t g_log_len = 0;

mock::GpioWrite g_history[kHistoryCapacity];
size_t g_history_len = 0;

} // namespace

namespace mock {

void reset() {
    g_now_ms = 0;
    for (uint8_t i = 0; i < kPinCount; i++) {
        g_pin_dir[i] = PinDir::Input;
        g_pin_level[i] = false;
    }
    for (uint8_t i = 0; i < kAdcChannels; i++) {
        g_adc[i] = 0;
    }
    g_uart_baud = 0;
    g_rx_len = 0;
    g_rx_pos = 0;
    g_tx_len = 0;
    g_log_len = 0;
    g_history_len = 0;
}

void set_now_ms(uint32_t ms) {
    g_now_ms = ms;
}

void advance_ms(uint32_t ms) {
    g_now_ms += ms;
}

PinDir gpio_dir(uint8_t pin) {
    if (pin >= kPinCount) {
        return PinDir::Input;
    }
    return g_pin_dir[pin];
}

void gpio_inject(uint8_t pin, bool level) {
    if (pin < kPinCount) {
        g_pin_level[pin] = level;
    }
}

size_t gpio_history_len() {
    return g_history_len;
}

GpioWrite gpio_history(size_t index) {
    GpioWrite empty = {0, false};
    if (index >= g_history_len) {
        return empty;
    }
    return g_history[index];
}

void adc_inject(uint8_t channel, uint16_t value) {
    if (channel < kAdcChannels) {
        g_adc[channel] = value;
    }
}

uint32_t uart_baud() {
    return g_uart_baud;
}

void uart_inject_rx(const uint8_t* data, size_t len) {
    if (len > kBufferSize) {
        len = kBufferSize;
    }
    memcpy(g_rx, data, len);
    g_rx_len = len;
    g_rx_pos = 0;
}

size_t uart_tx_len() {
    return g_tx_len;
}

const uint8_t* uart_tx_data() {
    return g_tx;
}

void uart_tx_clear() {
    g_tx_len = 0;
}

size_t log_len() {
    return g_log_len;
}

const uint8_t* log_data() {
    return g_log;
}

void log_clear() {
    g_log_len = 0;
}

} // namespace mock

// ─── obsidian::hal implementation (mock) ───

uint32_t now_ms() {
    return g_now_ms;
}

void delay_ms(uint32_t ms) {
    g_now_ms += ms;
}

void gpio_init(uint8_t pin, PinDir dir) {
    if (pin < kPinCount) {
        g_pin_dir[pin] = dir;
    }
}

void gpio_write(uint8_t pin, bool level) {
    if (pin < kPinCount) {
        g_pin_level[pin] = level;
    }
    if (g_history_len < kHistoryCapacity) {
        g_history[g_history_len].pin = pin;
        g_history[g_history_len].level = level;
        g_history_len++;
    } else {
        // Buffer full: drop the oldest entry and append at the end.
        for (size_t i = 1; i < kHistoryCapacity; i++) {
            g_history[i - 1] = g_history[i];
        }
        g_history[kHistoryCapacity - 1].pin = pin;
        g_history[kHistoryCapacity - 1].level = level;
    }
}

bool gpio_read(uint8_t pin) {
    if (pin >= kPinCount) {
        return false;
    }
    return g_pin_level[pin];
}

uint16_t adc_read(uint8_t channel) {
    if (channel >= kAdcChannels) {
        return 0;
    }
    return g_adc[channel];
}

void uart_init(uint32_t baud) {
    g_uart_baud = baud;
}

size_t uart_write(const uint8_t* data, size_t len) {
    if (len > kBufferSize - g_tx_len) {
        len = kBufferSize - g_tx_len;
    }
    memcpy(g_tx + g_tx_len, data, len);
    g_tx_len += len;
    return len;
}

size_t uart_read(uint8_t* buf, size_t len, uint32_t timeout_ms) {
    (void)timeout_ms; // The mock never blocks; 0 means "return what is ready".
    size_t available = g_rx_len - g_rx_pos;
    if (len > available) {
        len = available;
    }
    memcpy(buf, g_rx + g_rx_pos, len);
    g_rx_pos += len;
    return len;
}

void log_init(uint32_t baud) {
    (void)baud; // Nothing to record for the log port in the mock.
}

void log_write(const uint8_t* data, size_t len) {
    if (g_log_len >= kBufferSize - 1) {
        return; // No room for any data plus the NUL terminator.
    }
    size_t room = kBufferSize - 1 - g_log_len;
    if (len > room) {
        len = room;
    }
    memcpy(g_log + g_log_len, data, len);
    g_log_len += len;
    g_log[g_log_len] = '\0'; // NUL-terminate so tests can use string asserts.
}

} // namespace hal
} // namespace obsidian
