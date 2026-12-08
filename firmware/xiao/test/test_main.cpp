#include <unity.h>

#include "test_mock_hal.h"

void setUp() {
    obsidian::hal::mock::reset();
}
void tearDown() {}

void test_hal_delay_advances_clock();
void test_hal_set_now_ms();
void test_hal_log_write_captured();
void test_hal_uart_rx_inject_read();
void test_hal_uart_tx_captured();
void test_hal_uart_read_empty_returns_zero();
void test_hal_uart_init_records_baud();
void test_hal_uart_write_full_returns_accepted();
void test_hal_reset_clears_state();

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_hal_delay_advances_clock);
    RUN_TEST(test_hal_set_now_ms);
    RUN_TEST(test_hal_log_write_captured);
    RUN_TEST(test_hal_uart_rx_inject_read);
    RUN_TEST(test_hal_uart_tx_captured);
    RUN_TEST(test_hal_uart_read_empty_returns_zero);
    RUN_TEST(test_hal_uart_init_records_baud);
    RUN_TEST(test_hal_uart_write_full_returns_accepted);
    RUN_TEST(test_hal_reset_clears_state);
    return UNITY_END();
}