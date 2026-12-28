/**
 * @file test_hal.cpp
 * @brief Tests for the mock HAL (design D7, spec xiao-hal).
 */

#include <unity.h>

#include "test_mock_hal.h"
#include <hal/hal.h>

// ─── Clock ───

void test_hal_delay_advances_clock() {
    obsidian::hal::mock::set_now_ms(1000);
    obsidian::hal::delay_ms(25);
    TEST_ASSERT_EQUAL_UINT32(1025, obsidian::hal::now_ms());
}

void test_hal_set_now_ms() {
    obsidian::hal::mock::set_now_ms(42);
    TEST_ASSERT_EQUAL_UINT32(42, obsidian::hal::now_ms());
    obsidian::hal::mock::advance_ms(8);
    TEST_ASSERT_EQUAL_UINT32(50, obsidian::hal::now_ms());
}

// ─── Log ───

void test_hal_log_write_captured() {
    const uint8_t ab[] = {'a', 'b'};
    const uint8_t c[] = {'c'};
    obsidian::hal::log_write(ab, sizeof(ab));
    obsidian::hal::log_write(c, sizeof(c));
    TEST_ASSERT_EQUAL_UINT(3, obsidian::hal::mock::log_len());
    TEST_ASSERT_EQUAL_MEMORY("abc", obsidian::hal::mock::log_data(), 3);
}

// ─── UART RX ───

void test_hal_uart_rx_inject_read() {
    const uint8_t inject[] = {0x01, 0x02, 0x03};
    obsidian::hal::mock::uart_inject_rx(inject, sizeof(inject));
    uint8_t buf[8];
    size_t n = obsidian::hal::uart_read(buf, sizeof(buf), 0);
    TEST_ASSERT_EQUAL_UINT(3, n);
    TEST_ASSERT_EQUAL_MEMORY(inject, buf, 3);
}

void test_hal_uart_read_empty_returns_zero() {
    uint8_t buf[8];
    size_t n = obsidian::hal::uart_read(buf, sizeof(buf), 0);
    TEST_ASSERT_EQUAL_UINT(0, n);
}

// ─── UART TX ───

void test_hal_uart_tx_captured() {
    const uint8_t data[] = {0xDE, 0xAD, 0xBE, 0xEF};
    size_t written = obsidian::hal::uart_write(data, sizeof(data));
    TEST_ASSERT_EQUAL_UINT(sizeof(data), written);
    TEST_ASSERT_EQUAL_UINT(sizeof(data), obsidian::hal::mock::uart_tx_len());
    TEST_ASSERT_EQUAL_MEMORY(data, obsidian::hal::mock::uart_tx_data(), sizeof(data));
    // No echo into RX.
    uint8_t buf[8];
    TEST_ASSERT_EQUAL_UINT(0, obsidian::hal::uart_read(buf, sizeof(buf), 0));
}

void test_hal_uart_write_full_returns_accepted() {
    uint8_t data[300];
    for (size_t i = 0; i < sizeof(data); ++i) {
        data[i] = static_cast<uint8_t>(i);
    }
    size_t written = obsidian::hal::uart_write(data, sizeof(data));
    TEST_ASSERT_EQUAL_UINT(256, written);
    TEST_ASSERT_EQUAL_UINT(256, obsidian::hal::mock::uart_tx_len());
    TEST_ASSERT_EQUAL_MEMORY(data, obsidian::hal::mock::uart_tx_data(), 256);
}

// ─── UART init ───

void test_hal_uart_init_records_baud() {
    TEST_ASSERT_EQUAL_UINT32(0, obsidian::hal::mock::uart_baud());
    bool ok = obsidian::hal::uart_init(115200);
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_EQUAL_UINT32(115200, obsidian::hal::mock::uart_baud());
}

// ─── Critical section ───

void test_hal_critical_section_depth() {
    obsidian::hal::critical_enter();
    TEST_ASSERT_EQUAL_UINT16(1, obsidian::hal::mock::critical_depth());
    TEST_ASSERT_EQUAL_UINT32(1, obsidian::hal::mock::critical_enter_count());
    obsidian::hal::critical_exit();
    TEST_ASSERT_EQUAL_UINT16(0, obsidian::hal::mock::critical_depth());
    TEST_ASSERT_EQUAL_UINT32(1, obsidian::hal::mock::critical_enter_count());
}

// ─── Reset ───

void test_hal_reset_clears_state() {
    obsidian::hal::mock::set_now_ms(999);
    const uint8_t data[] = {1, 2, 3};
    obsidian::hal::uart_write(data, sizeof(data));
    obsidian::hal::log_write(data, sizeof(data));
    obsidian::hal::uart_init(9600);
    obsidian::hal::mock::uart_inject_rx(data, sizeof(data));

    obsidian::hal::mock::reset();

    TEST_ASSERT_EQUAL_UINT32(0, obsidian::hal::now_ms());
    TEST_ASSERT_EQUAL_UINT32(0, obsidian::hal::mock::uart_baud());
    TEST_ASSERT_EQUAL_UINT(0, obsidian::hal::mock::uart_tx_len());
    TEST_ASSERT_EQUAL_UINT(0, obsidian::hal::mock::log_len());
    uint8_t buf[8];
    TEST_ASSERT_EQUAL_UINT(0, obsidian::hal::uart_read(buf, sizeof(buf), 0));
}