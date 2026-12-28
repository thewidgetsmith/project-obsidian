/**
 * @file test_motor.cpp
 * @brief Tests for the motor safe state module.
 *
 * Runs against the mock HAL. Verifies the exact init ordering (OE high first,
 * OE low last), PWM pins low, and that 0x00 is shifted and latched.
 */
#include "config.h"
#include "motor.h"
#include "test_mock_hal.h"
#include "unity.h"

using namespace obsidian;

// ─── Helpers ───

static uint8_t reconstruct_shifted_byte(size_t start_index) {
    // Scan history from start_index, tracking data pin level and sampling on
    // each clock rising edge (MSB first).
    uint8_t result = 0;
    bool data_level = false;
    size_t len = hal::mock::gpio_history_len();

    for (size_t i = start_index; i < len; i++) {
        hal::mock::GpioWrite w = hal::mock::gpio_history(i);
        if (w.pin == CONFIG_SR_DATA_PIN) {
            data_level = w.level;
        } else if (w.pin == CONFIG_SR_CLOCK_PIN && w.level) {
            // Clock rising edge: sample data pin, MSB first.
            result = (uint8_t)((result << 1) | (data_level ? 1 : 0));
        }
    }
    return result;
}

static bool latch_pulsed(size_t start_index) {
    // Check that latch was written high at least once and its final write is low.
    bool saw_high = false;
    bool last_level = false;
    bool saw_any = false;
    size_t len = hal::mock::gpio_history_len();

    for (size_t i = start_index; i < len; i++) {
        hal::mock::GpioWrite w = hal::mock::gpio_history(i);
        if (w.pin == CONFIG_SR_LATCH_PIN) {
            saw_any = true;
            if (w.level) {
                saw_high = true;
            }
            last_level = w.level;
        }
    }
    return saw_any && saw_high && !last_level;
}

// ─── Tests ───

void test_motor_init_oe_high_first(void) {
    motor_init();
    hal::mock::GpioWrite w0 = hal::mock::gpio_history(0);
    TEST_ASSERT_EQUAL_UINT8(CONFIG_SR_OE_PIN, w0.pin);
    TEST_ASSERT_TRUE(w0.level);
}

void test_motor_init_oe_low_last(void) {
    motor_init();
    size_t len = hal::mock::gpio_history_len();
    TEST_ASSERT_TRUE(len > 0);
    hal::mock::GpioWrite w_last = hal::mock::gpio_history(len - 1);
    TEST_ASSERT_EQUAL_UINT8(CONFIG_SR_OE_PIN, w_last.pin);
    TEST_ASSERT_FALSE(w_last.level);
}

void test_motor_init_pwm_low(void) {
    motor_init();
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M1_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M2_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M3_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M4_PIN));
}

void test_motor_init_latches_zero(void) {
    motor_init();
    uint8_t shifted = reconstruct_shifted_byte(0);
    TEST_ASSERT_EQUAL_UINT8(0x00, shifted);
    TEST_ASSERT_TRUE(latch_pulsed(0));
}

void test_motor_outputs_enabled_after_init(void) {
    motor_init();
    TEST_ASSERT_TRUE(motor_outputs_enabled());
}

void test_motor_stop_pwm_low_and_latch(void) {
    motor_init();
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M1_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M2_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M3_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M4_PIN));

    size_t stop_start = hal::mock::gpio_history_len();
    motor_stop();

    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M1_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M2_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M3_PIN));
    TEST_ASSERT_FALSE(hal::gpio_read(CONFIG_MOTOR_PWM_M4_PIN));

    uint8_t shifted = reconstruct_shifted_byte(stop_start);
    TEST_ASSERT_EQUAL_UINT8(0x00, shifted);
    TEST_ASSERT_TRUE(latch_pulsed(stop_start));
}