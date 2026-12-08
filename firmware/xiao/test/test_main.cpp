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
void test_utils_log_print_no_newline();
void test_utils_log_println_appends_newline();
void test_utils_bit_set();
void test_utils_bit_clear();
void test_utils_bit_toggle();
void test_utils_bit_test();
void test_utils_bit_out_of_range();
void test_utils_clamp_i32();
void test_utils_format_hex();
void test_utils_format_u32();
void test_utils_format_u32_short_buffer();
void test_stubs_wifi_mgr_init();
void test_uart_if_init_opens_link_uart();
void test_uart_if_receive_frame();
void test_uart_if_two_frames_one_read();
void test_uart_if_interbyte_timeout();
void test_uart_if_send_builds_frame();
void test_app_init_returns_true();
void test_app_init_logs_in_order();
void test_app_loop_once_does_not_wait();
void test_app_format_summary_ok();
void test_app_format_summary_failed();
void test_app_format_summary_short_buffer();
void test_protocol_crc8_check_value();
void test_protocol_round_trip_len0();
void test_protocol_round_trip_len8();
void test_protocol_round_trip_len16();
void test_protocol_build_rejects_len17();
void test_protocol_build_rejects_short_buffer();
void test_protocol_bad_crc_rejected();
void test_protocol_bad_end_rejected();
void test_protocol_len_over_max_resyncs();
void test_protocol_timeout_discards_partial();
void test_protocol_resync_after_garbage();
void test_protocol_i16_little_endian();
void test_protocol_drive_layout();
void test_protocol_telemetry_layout();
void test_protocol_compiles_as_c();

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
    RUN_TEST(test_utils_log_print_no_newline);
    RUN_TEST(test_utils_log_println_appends_newline);
    RUN_TEST(test_utils_bit_set);
    RUN_TEST(test_utils_bit_clear);
    RUN_TEST(test_utils_bit_toggle);
    RUN_TEST(test_utils_bit_test);
    RUN_TEST(test_utils_bit_out_of_range);
    RUN_TEST(test_utils_clamp_i32);
    RUN_TEST(test_utils_format_hex);
    RUN_TEST(test_utils_format_u32);
    RUN_TEST(test_utils_format_u32_short_buffer);
    RUN_TEST(test_stubs_wifi_mgr_init);
    RUN_TEST(test_uart_if_init_opens_link_uart);
    RUN_TEST(test_uart_if_receive_frame);
    RUN_TEST(test_uart_if_two_frames_one_read);
    RUN_TEST(test_uart_if_interbyte_timeout);
    RUN_TEST(test_uart_if_send_builds_frame);
    RUN_TEST(test_app_init_returns_true);
    RUN_TEST(test_app_init_logs_in_order);
    RUN_TEST(test_app_loop_once_does_not_wait);
    RUN_TEST(test_app_format_summary_ok);
    RUN_TEST(test_app_format_summary_failed);
    RUN_TEST(test_app_format_summary_short_buffer);
    RUN_TEST(test_protocol_crc8_check_value);
    RUN_TEST(test_protocol_round_trip_len0);
    RUN_TEST(test_protocol_round_trip_len8);
    RUN_TEST(test_protocol_round_trip_len16);
    RUN_TEST(test_protocol_build_rejects_len17);
    RUN_TEST(test_protocol_build_rejects_short_buffer);
    RUN_TEST(test_protocol_bad_crc_rejected);
    RUN_TEST(test_protocol_bad_end_rejected);
    RUN_TEST(test_protocol_len_over_max_resyncs);
    RUN_TEST(test_protocol_timeout_discards_partial);
    RUN_TEST(test_protocol_resync_after_garbage);
    RUN_TEST(test_protocol_i16_little_endian);
    RUN_TEST(test_protocol_drive_layout);
    RUN_TEST(test_protocol_telemetry_layout);
    RUN_TEST(test_protocol_compiles_as_c);
    return UNITY_END();
}