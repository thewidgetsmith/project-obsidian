/**
 * @file test_app.cpp
 * @brief Tests for the application boot sequence and main-loop pass.
 *
 * Runs against the mock HAL. Verifies the exact boot order (motor safe state
 * first), the log output byte-for-byte, the link UART baud, that the loop
 * pass never waits, and the summary lines.
 */
#include "app.h"
#include "cmd_handler.h"
#include "config.h"
#include "motor.h"
#include "telemetry.h"
#include "test_mock_hal.h"
#include "unity.h"

using namespace obsidian;

// ─── Tests ───

void test_app_init_returns_true(void) {
    // Stubs return true, so all subsystems are ready.
    TEST_ASSERT_TRUE(app_init());
}

void test_app_init_motor_first(void) {
    // The first gpio_write is the OE pin written HIGH — motor safe state
    // happens before anything else.
    app_init();
    hal::mock::GpioWrite w = hal::mock::gpio_history(0);
    TEST_ASSERT_EQUAL_UINT8(CONFIG_SR_OE_PIN, w.pin);
    TEST_ASSERT_TRUE(w.level);
}

void test_app_init_logs_in_order(void) {
    app_init();
    const char* expected = "ATmega firmware starting\r\n"
                           "telemetry: OK\r\n"
                           "cmd_handler: OK\r\n"
                           "ATmega firmware initialized — all subsystems ready\r\n";
    TEST_ASSERT_EQUAL_STRING(expected, (const char*)hal::mock::log_data());
}

void test_app_init_opens_link_uart(void) {
    app_init();
    TEST_ASSERT_EQUAL_UINT32(115200, hal::mock::uart_baud());
}

void test_app_loop_once_does_not_wait(void) {
    // Reset handler state so earlier tests' drive cannot log `motion timeout`.
    cmd_handler_init();
    hal::mock::set_now_ms(500);
    app_loop_once();
    TEST_ASSERT_EQUAL_UINT32(500, hal::now_ms());
    TEST_ASSERT_EQUAL_UINT(0, hal::mock::log_len());
}

void test_app_log_summary_ok(void) {
    app_log_summary(0);
    const char* expected = "ATmega firmware initialized — all subsystems ready\r\n";
    TEST_ASSERT_EQUAL_STRING(expected, (const char*)hal::mock::log_data());
}

void test_app_log_summary_failed(void) {
    app_log_summary(2);
    const char* expected = "ATmega firmware initialized — 2 subsystem(s) FAILED\r\n";
    TEST_ASSERT_EQUAL_STRING(expected, (const char*)hal::mock::log_data());
}