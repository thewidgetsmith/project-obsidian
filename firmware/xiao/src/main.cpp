/**
 * @file main.cpp
 * @brief Entry point for the XIAO ESP32-S3 firmware (design D6).
 *
 * Includes no ESP-IDF header; the HAL hides the platform details.
 */

#include "app.h"
#include "config.h"
#include "hal/hal.h"

extern "C" void app_main() {
    app_init(); // result is in the log; keep running either way
    for (;;) {
        app_loop_once();
        obsidian::hal::delay_ms(CONFIG_LOOP_PERIOD_MS);
    }
}