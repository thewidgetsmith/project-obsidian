/**
 * @file test_telemetry.cpp
 * @brief Tests for the battery telemetry conversions and status flags.
 *
 * Covers the design D2 conversion order (no overflow) and the flag bits.
 */
#include "telemetry.h"
#include "unity.h"

// ─── Tests ───

void test_telemetry_voltage_conversion(void) {
    TEST_ASSERT_EQUAL_UINT16(7500, telemetry_voltage_mv(512));
}

void test_telemetry_current_conversion(void) {
    TEST_ASSERT_EQUAL_INT16(4882, telemetry_current_ma(612));
}

void test_telemetry_current_negative(void) {
    TEST_ASSERT_EQUAL_INT16(-4882, telemetry_current_ma(412));
}

void test_telemetry_flags_undervoltage_timeout(void) {
    TEST_ASSERT_EQUAL_UINT8(0x0B, telemetry_flags(10000, 0, true, true));
}

void test_telemetry_flags_overvoltage(void) {
    TEST_ASSERT_EQUAL_UINT8(0x04, telemetry_flags(13001, 0, false, false));
}

void test_telemetry_flags_overcurrent(void) {
    TEST_ASSERT_EQUAL_UINT8(0x10, telemetry_flags(12000, 10001, false, false));
}

void test_telemetry_flags_boundaries(void) {
    TEST_ASSERT_EQUAL_UINT8(0x00, telemetry_flags(13000, 10000, false, false));
}