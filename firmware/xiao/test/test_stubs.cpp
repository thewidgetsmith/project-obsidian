/**
 * @file test_stubs.cpp
 * @brief Tests for the wifi_mgr and uart_if stubs (design D7).
 */

#include <unity.h>

#include "test_mock_hal.h"
#include "uart_if.h"
#include "wifi_mgr.h"

// ─── wifi_mgr ───

void test_stubs_wifi_mgr_init() {
    TEST_ASSERT_TRUE(wifi_mgr_init());
}

// ─── uart_if ───

void test_stubs_uart_if_init() {
    TEST_ASSERT_TRUE(uart_if_init());
    TEST_ASSERT_EQUAL_UINT32(115200, obsidian::hal::mock::uart_baud());
}