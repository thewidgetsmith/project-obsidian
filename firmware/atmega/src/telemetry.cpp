/**
 * @file telemetry.cpp
 * @brief Battery telemetry module stub.
 *
 * TODO(add-battery-telemetry): replace this stub with the real implementation
 * that samples the battery ADC and reports telemetry over the link.
 */
#include "telemetry.h"

#include <stdint.h>

#include "config.h"
#include "protocol.h"

// ─── Public API ───

bool telemetry_init() {
    // TODO(add-battery-telemetry): configure the battery ADC channel.
    return true;
}

void telemetry_poll() {
    // TODO(add-battery-telemetry): sample the battery ADC and report.
}

uint16_t telemetry_voltage_mv(uint16_t raw_avg) {
    return (uint16_t)(((uint32_t)raw_avg * CONFIG_ADC_REF_MV / 1024) *
                      CONFIG_BATT_VDIV_RATIO_X1000 / 1000);
}

int16_t telemetry_current_ma(uint16_t raw_avg) {
    return (int16_t)(((int32_t)raw_avg - CONFIG_BATT_CURRENT_OFFSET_RAW) * 78125 /
                     (16 * CONFIG_BATT_CURRENT_MV_PER_A));
}

uint8_t telemetry_flags(uint16_t voltage_mv, int16_t current_ma, bool motors_enabled,
                        bool link_timeout) {
    uint8_t flags = 0;
    if (motors_enabled) {
        flags |= PROTOCOL_FLAG_MOTORS_ENABLED;
    }
    if (link_timeout) {
        flags |= PROTOCOL_FLAG_LINK_TIMEOUT;
    }
    if (voltage_mv > CONFIG_BATT_OVERVOLT_MV) {
        flags |= PROTOCOL_FLAG_OVERVOLTAGE;
    }
    if (voltage_mv < CONFIG_BATT_UNDERVOLT_MV) {
        flags |= PROTOCOL_FLAG_UNDERVOLTAGE;
    }
    if (current_ma > CONFIG_BATT_OVERCURRENT_MA) {
        flags |= PROTOCOL_FLAG_OVERCURRENT;
    }
    return flags;
}
