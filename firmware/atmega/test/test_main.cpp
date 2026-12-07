/**
 * @file test_main.cpp
 * @brief Unity test runner for the ATmega328P host unit tests.
 *
 * Resets the mock HAL before every test and registers every test function.
 */
#include <stdio.h>

#include "test_mock_hal.h"
#include "unity.h"

// ─── Test declarations ───

// test_utils.cpp
void test_utils_bit_set(void);
void test_utils_bit_clear(void);
void test_utils_bit_toggle(void);
void test_utils_bit_test(void);
void test_utils_bit_high_bits(void);
void test_utils_clamp_i32(void);
void test_utils_format_hex(void);
void test_utils_format_u32(void);
void test_utils_log_print_p(void);
void test_utils_log_println_p(void);

// test_hal.cpp
void test_hal_delay_advances_clock(void);
void test_hal_gpio_write_read(void);
void test_hal_gpio_history_order(void);
void test_hal_adc_inject(void);
void test_hal_adc_default_zero(void);
void test_hal_uart_rx_inject_read(void);
void test_hal_uart_tx_captured(void);
void test_hal_uart_read_empty_returns_zero(void);
void test_hal_log_separate_from_uart(void);

// ─── Unity hooks ───

void setUp(void) {
    obsidian::hal::mock::reset();
}

void tearDown(void) {}

// ─── Runner ───

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_utils_bit_set);
    RUN_TEST(test_utils_bit_clear);
    RUN_TEST(test_utils_bit_toggle);
    RUN_TEST(test_utils_bit_test);
    RUN_TEST(test_utils_bit_high_bits);
    RUN_TEST(test_utils_clamp_i32);
    RUN_TEST(test_utils_format_hex);
    RUN_TEST(test_utils_format_u32);
    RUN_TEST(test_utils_log_print_p);
    RUN_TEST(test_utils_log_println_p);
    RUN_TEST(test_hal_delay_advances_clock);
    RUN_TEST(test_hal_gpio_write_read);
    RUN_TEST(test_hal_gpio_history_order);
    RUN_TEST(test_hal_adc_inject);
    RUN_TEST(test_hal_adc_default_zero);
    RUN_TEST(test_hal_uart_rx_inject_read);
    RUN_TEST(test_hal_uart_tx_captured);
    RUN_TEST(test_hal_uart_read_empty_returns_zero);
    RUN_TEST(test_hal_log_separate_from_uart);
    return UNITY_END();
}
