/**
 * @file config.h
 * @brief Compile-time configuration for the ATmega328P motor controller.
 *
 * Tunable pins, baud rates and channel numbers. Plain C++ header;
 * compiles as C and C++.
 */
#ifndef CONFIG_H
#define CONFIG_H

// ─── Baud / log ───
#define CONFIG_UART_BAUD 115200  ///< Link UART baud rate
#define CONFIG_LOG_BAUD 115200   ///< Debug log port baud rate
#define CONFIG_LOG_TX_PIN 2      ///< D2 — log TX
#define CONFIG_LOG_RX_PIN 17     ///< A3 — log RX (unused)
#define CONFIG_LOOP_PERIOD_MS 10 ///< Main loop period in milliseconds

// ─── Motor PWM ───
#define CONFIG_MOTOR_PWM_M1_PIN 11 ///< D11 — motor 1 PWM
#define CONFIG_MOTOR_PWM_M2_PIN 3  ///< D3 — motor 2 PWM
#define CONFIG_MOTOR_PWM_M3_PIN 6  ///< D6 — motor 3 PWM
#define CONFIG_MOTOR_PWM_M4_PIN 5  ///< D5 — motor 4 PWM

// ─── Shift register ───
#define CONFIG_SR_CLOCK_PIN 4  ///< D4 — shift register clock
#define CONFIG_SR_LATCH_PIN 12 ///< D12 — shift register latch
#define CONFIG_SR_DATA_PIN 8   ///< D8 — shift register data
#define CONFIG_SR_OE_PIN 7     ///< D7 — shift register output enable

// ─── Servo ───
#define CONFIG_SERVO_GIMBAL_PIN 9 ///< D9 — gimbal servo

// ─── ADC ───
#define CONFIG_ADC_VOLTAGE_CHANNEL 0 ///< ADC channel for battery voltage
#define CONFIG_ADC_CURRENT_CHANNEL 1 ///< ADC channel for current sense

// ─── Battery telemetry ───
#define CONFIG_TELEMETRY_PERIOD_MS 100 ///< Telemetry send period in milliseconds
#define CONFIG_ADC_REF_MV 5000         ///< ADC reference voltage in millivolts
#define CONFIG_BATT_VDIV_RATIO_X1000                                                               \
    3000 ///< Battery divider ratio ×1000 (placeholder until HIL calibration)
#define CONFIG_BATT_CURRENT_OFFSET_RAW 512 ///< Current-sense offset in raw ADC counts
#define CONFIG_BATT_CURRENT_MV_PER_A                                                               \
    100 ///< Current-sense sensitivity in mV per amp (placeholder until HIL calibration)
#define CONFIG_BATT_OVERVOLT_MV 13000    ///< Overvoltage threshold in millivolts
#define CONFIG_BATT_UNDERVOLT_MV 10500   ///< Undervoltage threshold in millivolts
#define CONFIG_BATT_OVERCURRENT_MA 10000 ///< Overcurrent threshold in milliamps

// ─── Command handler ───
#define CONFIG_MOTION_TIMEOUT_MS 100   ///< Drive command timeout in milliseconds
#define CONFIG_CMD_LOG_INTERVAL_MS 100 ///< Minimum interval between command log lines

#endif // CONFIG_H
