/**
 * @file app.cpp
 * @brief Application boot sequence and main-loop pass.
 *
 * All hardware access goes through obsidian::hal so this module links against
 * the mock in the host unit tests. No heap, no floats, no std::.
 */
#include "app.h"

#include <stdint.h>

#include "cmd_handler.h"
#include "config.h"
#include "hal/hal.h"
#include "motor.h"
#include "telemetry.h"
#include "utils/utils.h"

using namespace obsidian;

// ─── Public API ───

bool app_init() {
    // 1. Motor safe state — before anything else.
    motor_init();

    // 2. Log port and link UART.
    hal::log_init(CONFIG_LOG_BAUD);
    hal::uart_init(CONFIG_UART_BAUD);

    // 3. Boot banner.
    utils::log_println_P(PSTR("ATmega firmware starting"));

    // 4. Telemetry module.
    uint8_t failures = 0;
    bool ok = telemetry_init();
    utils::log_print_P(PSTR("telemetry: "));
    if (ok) {
        utils::log_println_P(PSTR("OK"));
    } else {
        utils::log_println_P(PSTR("FAIL"));
        failures++;
    }

    // 5. Command handler module.
    ok = cmd_handler_init();
    utils::log_print_P(PSTR("cmd_handler: "));
    if (ok) {
        utils::log_println_P(PSTR("OK"));
    } else {
        utils::log_println_P(PSTR("FAIL"));
        failures++;
    }

    // 6. Summary line.
    app_log_summary(failures);
    return failures == 0;
}

void app_loop_once() {
    cmd_handler_poll();
    telemetry_poll();
}

void app_log_summary(uint8_t failures) {
    if (failures == 0) {
        utils::log_println_P(PSTR("ATmega firmware initialized — all subsystems ready"));
    } else {
        utils::log_print_P(PSTR("ATmega firmware initialized — "));
        char buf[12];
        size_t n = utils::format_u32(failures, buf);
        hal::log_write(reinterpret_cast<const uint8_t*>(buf), n);
        utils::log_println_P(PSTR(" subsystem(s) FAILED"));
    }
}