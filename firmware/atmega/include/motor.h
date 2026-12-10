/**
 * @file motor.h
 * @brief Motor safe state: PWM pins low and the direction shift register
 *        cleared through the clock/latch/data/OE pins.
 *
 * Free functions in the global namespace. No heap, no floats, no `std::`.
 */
#ifndef MOTOR_H
#define MOTOR_H

/**
 * @brief Put the motor outputs into the safe state.
 *
 * Order: shift-register OE high first, then all four PWM pins low, then the
 * clock/latch/data pins low and 0x00 shifted out and latched, and finally OE
 * low.
 */
void motor_init();

/**
 * @brief Stop the motors: all PWM pins low, 0x00 shifted out and latched.
 *
 * Does not touch OE; OE is managed by motor_init().
 */
void motor_stop();

/**
 * @return true when OE was last written low (outputs enabled).
 */
bool motor_outputs_enabled();

#endif // MOTOR_H