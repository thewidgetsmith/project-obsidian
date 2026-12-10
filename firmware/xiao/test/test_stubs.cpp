/**
 * @file test_stubs.cpp
 * @brief Tests for the wifi_mgr stub (design D7).
 */

#include <unity.h>

#include "test_mock_hal.h"
#include "wifi_mgr.h"

// ─── wifi_mgr ───

void test_stubs_wifi_mgr_init() {
    TEST_ASSERT_TRUE(wifi_mgr_init());
}
