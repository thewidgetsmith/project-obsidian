/**
 * @file telemetry.cpp
 * @brief Battery telemetry: samples the battery ADC and reports telemetry
 *        over the link at CONFIG_TELEMETRY_PERIOD_MS intervals.
 *
 * All hardware access goes through obsidian::hal so this module links against
 * the mock in the host unit tests. No heap, no floats, no std::.
 */
#include "telemetry.h"

#include <stdint.h>

#include "cmd_handler.h"
#include "config.h"
#include "hal/hal.h"
#include "motor.h"
#include "protocol.h"
#include "uart_if.h"

using namespace obsidian;

// ─── Module state ───

static uint32_t g_last_send_ms = 0; ///< Time the last telemetry frame was sent

// ─── Public API ───

bool telemetry_init() {
    g_last_send_ms = hal::now_ms();
    return true;
}

void telemetry_poll() {
    const uint32_t now = hal::now_ms();
    if (now - g_last_send_ms < CONFIG_TELEMETRY_PERIOD_MS) {
        return;
    }
    g_last_send_ms = now;

    // 8-sample average of each channel.
    uint32_t vsum = 0;
    uint32_t isum = 0;
    for (uint8_t i = 0; i < 8; i++) {
        vsum += hal::adc_read(CONFIG_ADC_VOLTAGE_CHANNEL);
        isum += hal::adc_read(CONFIG_ADC_CURRENT_CHANNEL);
    }
    const uint16_t vavg = (uint16_t)(vsum >> 3);
    const uint16_t iavg = (uint16_t)(isum >> 3);

    const uint16_t voltage_mv = telemetry_voltage_mv(vavg);
    const int16_t current_ma = telemetry_current_ma(iavg);
    const uint8_t flags = telemetry_flags(voltage_mv, current_ma, motor_outputs_enabled(),
                                          cmd_handler_is_timed_out());

    protocol_telemetry_t t = {voltage_mv, current_ma, flags};
    uint8_t payload[PROTOCOL_LEN_TELEMETRY];
    protocol_encode_telemetry(&t, payload);
    uart_if_send(PROTOCOL_CMD_TELEMETRY, payload, PROTOCOL_LEN_TELEMETRY);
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
