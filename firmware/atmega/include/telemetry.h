/**
 * @file telemetry.h
 * @brief Battery telemetry module stub: battery voltage and link heartbeat
 *        reporting, to be implemented by the add-battery-telemetry change.
 *
 * Free functions in the global namespace. No heap, no floats, no `std::`.
 */
#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize the telemetry module.
 *
 * @return true — stub; the real implementation will configure the ADC.
 */
bool telemetry_init();

/**
 * @brief Poll telemetry state and report over the link.
 *
 * No-op stub; the real implementation will sample the battery ADC.
 */
void telemetry_poll();

/**
 * @brief Convert a raw battery voltage ADC average to millivolts.
 *
 * @param raw_avg Averaged raw ADC value (0..1023).
 * @return Battery voltage in millivolts.
 */
uint16_t telemetry_voltage_mv(uint16_t raw_avg);

/**
 * @brief Convert a raw current-sense ADC average to milliamps.
 *
 * @param raw_avg Averaged raw ADC value (0..1023).
 * @return Battery current in milliamps; negative when below the offset.
 */
int16_t telemetry_current_ma(uint16_t raw_avg);

/**
 * @brief Compute the telemetry status flags.
 *
 * @param voltage_mv Battery voltage in millivolts.
 * @param current_ma Battery current in milliamps.
 * @param motors_enabled true when motor outputs are enabled.
 * @param link_timeout true when the link command has timed out.
 * @return Bitwise OR of the PROTOCOL_FLAG_* bits; bits 5–7 are never set.
 */
uint8_t telemetry_flags(uint16_t voltage_mv, int16_t current_ma, bool motors_enabled,
                        bool link_timeout);

#endif // TELEMETRY_H
