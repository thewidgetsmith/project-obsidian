/**
 * @file test_mock_hal.cpp
 * @brief Mock `obsidian::hal` implementation and test controls (design D3).
 *
 * Replaces the real HAL at link time in host test builds. Fixed-size
 * static storage: 256-byte RX and TX buffers, 512-byte log buffer.
 * `uart_write` and `log_write` store bytes until full and drop the rest;
 * `uart_write` returns the number stored.
 */

#include "test_mock_hal.h"

#include <hal/hal.h>

#include <string.h>

namespace {

constexpr size_t kRxSize = 256;
constexpr size_t kTxSize = 256;
constexpr size_t kLogSize = 512;

uint32_t g_now_ms = 0;
uint32_t g_baud = 0;

uint8_t g_rx[kRxSize];
size_t g_rx_len = 0;
size_t g_rx_head = 0;

uint8_t g_tx[kTxSize];
size_t g_tx_len = 0;

uint8_t g_log[kLogSize];
size_t g_log_len = 0;

uint16_t g_critical_depth = 0;
uint32_t g_critical_enter_count = 0;

} // namespace

namespace obsidian::hal {

// ─── Time ───

uint32_t now_ms() {
    return g_now_ms;
}

void delay_ms(uint32_t ms) {
    g_now_ms += ms;
}

// ─── Logging ───

void log_write(const uint8_t* data, size_t len) {
    size_t space = kLogSize - g_log_len;
    size_t n = (len < space) ? len : space;
    memcpy(&g_log[g_log_len], data, n);
    g_log_len += n;
}

// ─── UART link ───

bool uart_init(uint32_t baud) {
    g_baud = baud;
    return true;
}

size_t uart_write(const uint8_t* data, size_t len) {
    size_t space = kTxSize - g_tx_len;
    size_t n = (len < space) ? len : space;
    memcpy(&g_tx[g_tx_len], data, n);
    g_tx_len += n;
    return n;
}

size_t uart_read(uint8_t* buf, size_t len, uint32_t timeout_ms) {
    (void)timeout_ms;
    size_t available = g_rx_len - g_rx_head;
    size_t n = (len < available) ? len : available;
    for (size_t i = 0; i < n; ++i) {
        buf[i] = g_rx[(g_rx_head + i) % kRxSize];
    }
    g_rx_head = (g_rx_head + n) % kRxSize;
    if (g_rx_head == 0) {
        g_rx_len = 0;
    }
    return n;
}

void critical_enter() {
    ++g_critical_depth;
    ++g_critical_enter_count;
}

void critical_exit() {
    if (g_critical_depth > 0) {
        --g_critical_depth;
    }
}

} // namespace obsidian::hal

namespace obsidian::hal::mock {

// ─── Clock ───

void reset() {
    g_now_ms = 0;
    g_baud = 0;
    g_rx_len = 0;
    g_rx_head = 0;
    g_tx_len = 0;
    g_log_len = 0;
    g_critical_depth = 0;
    g_critical_enter_count = 0;
}

void set_now_ms(uint32_t ms) {
    g_now_ms = ms;
}

void advance_ms(uint32_t ms) {
    g_now_ms += ms;
}

// ─── UART ───

uint32_t uart_baud() {
    return g_baud;
}

void uart_inject_rx(const uint8_t* data, size_t len) {
    size_t space = kRxSize - (g_rx_len - g_rx_head);
    size_t n = (len < space) ? len : space;
    for (size_t i = 0; i < n; ++i) {
        g_rx[(g_rx_len + i) % kRxSize] = data[i];
    }
    g_rx_len += n;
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

// ─── Log ───

size_t log_len() {
    return g_log_len;
}

const uint8_t* log_data() {
    return g_log;
}

void log_clear() {
    g_log_len = 0;
}

// ─── Critical section ───

uint16_t critical_depth() {
    return g_critical_depth;
}

uint32_t critical_enter_count() {
    return g_critical_enter_count;
}

} // namespace obsidian::hal::mock