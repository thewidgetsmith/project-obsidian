/**
 * @file test_stubs.cpp
 * @brief Tests for the telemetry and uart_if module stubs.
 *
 * Verifies the stubs return true from their init functions so the main loop
 * can call them unconditionally.
 */
#include "telemetry.h"
#include "uart_if.h"
#include "unity.h"

// ─── Tests ───

void test_stubs_telemetry_init(void) {
    TEST_ASSERT_TRUE(telemetry_init());
}

void test_stubs_uart_if_init(void) {
    TEST_ASSERT_TRUE(uart_if_init());
}
