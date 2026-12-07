/**
 * @file telemetry.cpp
 * @brief Battery telemetry module stub.
 *
 * TODO(add-battery-telemetry): replace this stub with the real implementation
 * that samples the battery ADC and reports telemetry over the link.
 */
#include "telemetry.h"

// ─── Public API ───

bool telemetry_init() {
    // TODO(add-battery-telemetry): configure the battery ADC channel.
    return true;
}

void telemetry_poll() {
    // TODO(add-battery-telemetry): sample the battery ADC and report.
}
