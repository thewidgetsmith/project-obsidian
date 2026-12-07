/**
 * @file test_hal.cpp
 * @brief Tests for the HAL contract via the mock implementation.
 *
 * These tests run against the mock (test/test_mock_hal.cpp), not the real
 * Arduino HAL, and validate that the mock honors the HAL contract.
 */
#include "test_mock_hal.h"
#include "unity.h"

using namespace obsidian;

void test_hal_delay_advances_clock(void) {
    hal::mock::set_now_ms(1000);
    hal::delay_ms(25);
    TEST_ASSERT_EQUAL_UINT32(1025, hal::now_ms());
}

void test_hal_gpio_write_read(void) {
    hal::gpio_init(7, hal::PinDir::Output);
    hal::gpio_write(7, true);
    TEST_ASSERT_TRUE(hal::gpio_read(7));
    hal::gpio_write(7, false);
    TEST_ASSERT_FALSE(hal::gpio_read(7));
}

void test_hal_gpio_history_order(void) {
    hal::gpio_write(7, true);
    hal::gpio_write(7, false);
    TEST_ASSERT_EQUAL_UINT(2, hal::mock::gpio_history_len());
    hal::mock::GpioWrite w0 = hal::mock::gpio_history(0);
    TEST_ASSERT_EQUAL_UINT8(7, w0.pin);
    TEST_ASSERT_TRUE(w0.level);
    hal::mock::GpioWrite w1 = hal::mock::gpio_history(1);
    TEST_ASSERT_EQUAL_UINT8(7, w1.pin);
    TEST_ASSERT_FALSE(w1.level);
}

void test_hal_adc_inject(void) {
    hal::mock::adc_inject(0, 512);
    TEST_ASSERT_EQUAL_UINT16(512, hal::adc_read(0));
    TEST_ASSERT_EQUAL_UINT16(0, hal::adc_read(1));
}

void test_hal_adc_default_zero(void) {
    TEST_ASSERT_EQUAL_UINT16(0, hal::adc_read(0));
    TEST_ASSERT_EQUAL_UINT16(0, hal::adc_read(1));
    TEST_ASSERT_EQUAL_UINT16(0, hal::adc_read(7));
}

void test_hal_uart_rx_inject_read(void) {
    const uint8_t inject[] = {0x01, 0x02, 0x03};
    hal::mock::uart_inject_rx(inject, 3);
    uint8_t buf[8];
    size_t n = hal::uart_read(buf, 8, 0);
    TEST_ASSERT_EQUAL_UINT(3, n);
    TEST_ASSERT_EQUAL_UINT8(1, buf[0]);
    TEST_ASSERT_EQUAL_UINT8(2, buf[1]);
    TEST_ASSERT_EQUAL_UINT8(3, buf[2]);
}

void test_hal_uart_tx_captured(void) {
    const uint8_t d[4] = {9, 8, 7, 6};
    hal::uart_write(d, 4);
    TEST_ASSERT_EQUAL_UINT(4, hal::mock::uart_tx_len());
    const uint8_t* tx = hal::mock::uart_tx_data();
    TEST_ASSERT_EQUAL_UINT8(9, tx[0]);
    TEST_ASSERT_EQUAL_UINT8(8, tx[1]);
    TEST_ASSERT_EQUAL_UINT8(7, tx[2]);
    TEST_ASSERT_EQUAL_UINT8(6, tx[3]);
    // RX side unaffected (nothing echoed).
    uint8_t buf[8];
    TEST_ASSERT_EQUAL_UINT(0, hal::uart_read(buf, 8, 0));
}

void test_hal_uart_read_empty_returns_zero(void) {
    uint8_t buf[8];
    TEST_ASSERT_EQUAL_UINT(0, hal::uart_read(buf, 8, 0));
}

void test_hal_log_separate_from_uart(void) {
    const uint8_t d[2] = {'h', 'i'};
    hal::log_write(d, 2);
    TEST_ASSERT_EQUAL_UINT(2, hal::mock::log_len());
    TEST_ASSERT_EQUAL_MEMORY("hi", hal::mock::log_data(), 2);
    // Logs never touch the link UART.
    TEST_ASSERT_EQUAL_UINT(0, hal::mock::uart_tx_len());
}