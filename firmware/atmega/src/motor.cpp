/**
 * @file motor.cpp
 * @brief Motor safe state implementation.
 *
 * All hardware access goes through obsidian::hal so this module links against
 * the mock in the host unit tests. No heap, no floats, no std::.
 */
#include "motor.h"

#include <stdint.h>

#include "config.h"
#include "hal/hal.h"

using namespace obsidian;

// ─── Shadow state ───

static uint8_t s_latched = 0;
static bool outputs_enabled = false;

// ─── Shift register helpers ───

static void shift_out_byte(uint8_t value) {
    // Shift MSB first: for each bit, set data pin, pulse clock high then low.
    for (int8_t i = 7; i >= 0; i--) {
        bool bit = (value & (uint8_t{1} << i)) != 0;
        hal::gpio_write(CONFIG_SR_DATA_PIN, bit);
        hal::gpio_write(CONFIG_SR_CLOCK_PIN, true);
        hal::gpio_write(CONFIG_SR_CLOCK_PIN, false);
    }
    // Latch: pulse high then low.
    hal::gpio_write(CONFIG_SR_LATCH_PIN, true);
    hal::gpio_write(CONFIG_SR_LATCH_PIN, false);
    s_latched = value;
}

// ─── Public API ───

void motor_init() {
    // 1. OE HIGH FIRST — disable the shift register outputs (OE is active-low).
    hal::gpio_init(CONFIG_SR_OE_PIN, hal::PinDir::Output);
    hal::gpio_write(CONFIG_SR_OE_PIN, true);
    outputs_enabled = false;

    // 2. All PWM pins low.
    hal::gpio_init(CONFIG_MOTOR_PWM_M1_PIN, hal::PinDir::Output);
    hal::gpio_write(CONFIG_MOTOR_PWM_M1_PIN, false);
    hal::gpio_init(CONFIG_MOTOR_PWM_M2_PIN, hal::PinDir::Output);
    hal::gpio_write(CONFIG_MOTOR_PWM_M2_PIN, false);
    hal::gpio_init(CONFIG_MOTOR_PWM_M3_PIN, hal::PinDir::Output);
    hal::gpio_write(CONFIG_MOTOR_PWM_M3_PIN, false);
    hal::gpio_init(CONFIG_MOTOR_PWM_M4_PIN, hal::PinDir::Output);
    hal::gpio_write(CONFIG_MOTOR_PWM_M4_PIN, false);

    // 3. Clock, latch, data pins to output and low; shift out 0x00; latch.
    hal::gpio_init(CONFIG_SR_CLOCK_PIN, hal::PinDir::Output);
    hal::gpio_write(CONFIG_SR_CLOCK_PIN, false);
    hal::gpio_init(CONFIG_SR_LATCH_PIN, hal::PinDir::Output);
    hal::gpio_write(CONFIG_SR_LATCH_PIN, false);
    hal::gpio_init(CONFIG_SR_DATA_PIN, hal::PinDir::Output);
    hal::gpio_write(CONFIG_SR_DATA_PIN, false);
    shift_out_byte(0x00);

    // 4. OE LOW LAST — enable the shift register outputs (OE is active-low).
    hal::gpio_write(CONFIG_SR_OE_PIN, false);
    outputs_enabled = true;
}

void motor_stop() {
    // All PWM pins low.
    hal::gpio_write(CONFIG_MOTOR_PWM_M1_PIN, false);
    hal::gpio_write(CONFIG_MOTOR_PWM_M2_PIN, false);
    hal::gpio_write(CONFIG_MOTOR_PWM_M3_PIN, false);
    hal::gpio_write(CONFIG_MOTOR_PWM_M4_PIN, false);

    // Shift out 0x00 and latch. OE is not touched here.
    shift_out_byte(0x00);
}

bool motor_outputs_enabled() {
    return outputs_enabled;
}