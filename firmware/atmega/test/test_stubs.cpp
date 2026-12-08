/**
 * @file test_stubs.cpp
 * @brief Tests for the telemetry module stub.
 *
 * Verifies the stub returns true from its init function so the main loop can
 * call it unconditionally.
 */
#include "telemetry.h"
#include "unity.h"

// ─── Tests ───

void test_stubs_telemetry_init(void) {
    TEST_ASSERT_TRUE(telemetry_init());
}
