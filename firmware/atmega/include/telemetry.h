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

#endif // TELEMETRY_H
