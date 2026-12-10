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

// test_motor.cpp
void test_motor_init_oe_high_first(void);
void test_motor_init_oe_low_last(void);
void test_motor_init_pwm_low(void);
void test_motor_init_latches_zero(void);
void test_motor_stop_pwm_low_and_latch(void);
void test_motor_outputs_enabled_after_init(void);

// test_stubs.cpp
void test_stubs_telemetry_init(void);

// test_telemetry.cpp
void test_telemetry_voltage_conversion(void);
void test_telemetry_current_conversion(void);
void test_telemetry_current_negative(void);
void test_telemetry_flags_undervoltage_timeout(void);
void test_telemetry_flags_overvoltage(void);
void test_telemetry_flags_overcurrent(void);
void test_telemetry_flags_boundaries(void);
void test_telemetry_flags_reserved_bits_zero(void);
void test_telemetry_averages_8_samples(void);
void test_telemetry_sends_at_10hz(void);

// test_uart_if.cpp
void test_uart_if_receive_frame(void);
void test_uart_if_two_frames_one_read(void);
void test_uart_if_interbyte_timeout(void);
void test_uart_if_send_builds_frame(void);

// test_cmd_handler.cpp
void test_cmd_handler_starts_timed_out(void);
void test_cmd_handler_drive_stored_and_acked(void);
void test_cmd_handler_drive_range_error_keeps_previous(void);
void test_cmd_handler_wrong_len_range_error(void);
void test_cmd_handler_unknown_command(void);
void test_cmd_handler_reserved_id_unknown(void);
void test_cmd_handler_stop_zeroes(void);
void test_cmd_handler_hello_ack_ok(void);
void test_cmd_handler_hello_ack_mismatch(void);
void test_cmd_handler_gimbal_angle(void);
void test_cmd_handler_no_timeout_at_99ms(void);
void test_cmd_handler_timeout_at_100ms(void);
void test_cmd_handler_log_rate_limited(void);

// test_protocol.cpp
void test_protocol_crc8_check_value(void);
void test_protocol_round_trip_len0(void);
void test_protocol_round_trip_len8(void);
void test_protocol_round_trip_len16(void);
void test_protocol_build_rejects_len17(void);
void test_protocol_build_rejects_short_buffer(void);
void test_protocol_bad_crc_rejected(void);
void test_protocol_bad_end_rejected(void);
void test_protocol_len_over_max_resyncs(void);
void test_protocol_timeout_discards_partial(void);
void test_protocol_resync_after_garbage(void);
void test_protocol_i16_little_endian(void);
void test_protocol_drive_layout(void);
void test_protocol_telemetry_layout(void);
void test_protocol_compiles_as_c(void);

// test_app.cpp
void test_app_init_returns_true(void);
void test_app_init_motor_first(void);
void test_app_init_logs_in_order(void);
void test_app_init_opens_link_uart(void);
void test_app_loop_once_does_not_wait(void);
void test_app_log_summary_ok(void);
void test_app_log_summary_failed(void);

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
    RUN_TEST(test_motor_init_oe_high_first);
    RUN_TEST(test_motor_init_oe_low_last);
    RUN_TEST(test_motor_init_pwm_low);
    RUN_TEST(test_motor_init_latches_zero);
    RUN_TEST(test_motor_stop_pwm_low_and_latch);
    RUN_TEST(test_motor_outputs_enabled_after_init);
    RUN_TEST(test_stubs_telemetry_init);
    RUN_TEST(test_telemetry_voltage_conversion);
    RUN_TEST(test_telemetry_current_conversion);
    RUN_TEST(test_telemetry_current_negative);
    RUN_TEST(test_telemetry_flags_undervoltage_timeout);
    RUN_TEST(test_telemetry_flags_overvoltage);
    RUN_TEST(test_telemetry_flags_overcurrent);
    RUN_TEST(test_telemetry_flags_boundaries);
    RUN_TEST(test_telemetry_flags_reserved_bits_zero);
    RUN_TEST(test_telemetry_averages_8_samples);
    RUN_TEST(test_telemetry_sends_at_10hz);
    RUN_TEST(test_uart_if_receive_frame);
    RUN_TEST(test_uart_if_two_frames_one_read);
    RUN_TEST(test_uart_if_interbyte_timeout);
    RUN_TEST(test_uart_if_send_builds_frame);
    RUN_TEST(test_cmd_handler_starts_timed_out);
    RUN_TEST(test_cmd_handler_drive_stored_and_acked);
    RUN_TEST(test_cmd_handler_drive_range_error_keeps_previous);
    RUN_TEST(test_cmd_handler_wrong_len_range_error);
    RUN_TEST(test_cmd_handler_unknown_command);
    RUN_TEST(test_cmd_handler_reserved_id_unknown);
    RUN_TEST(test_cmd_handler_stop_zeroes);
    RUN_TEST(test_cmd_handler_hello_ack_ok);
    RUN_TEST(test_cmd_handler_hello_ack_mismatch);
    RUN_TEST(test_cmd_handler_gimbal_angle);
    RUN_TEST(test_cmd_handler_no_timeout_at_99ms);
    RUN_TEST(test_cmd_handler_timeout_at_100ms);
    RUN_TEST(test_cmd_handler_log_rate_limited);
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
    RUN_TEST(test_app_init_returns_true);
    RUN_TEST(test_app_init_motor_first);
    RUN_TEST(test_app_init_logs_in_order);
    RUN_TEST(test_app_init_opens_link_uart);
    RUN_TEST(test_app_loop_once_does_not_wait);
    RUN_TEST(test_app_log_summary_ok);
    RUN_TEST(test_app_log_summary_failed);
    return UNITY_END();
}
