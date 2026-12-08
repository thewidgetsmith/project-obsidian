/**
 * @file main.cpp
 * @brief Entry point for the XIAO ESP32-S3 firmware.
 *
 * Placeholder: loops forever, yielding to FreeRTOS every second. Task 4.2
 * replaces this with the real boot sequence and main loop.
 */

#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif // ESP_PLATFORM

extern "C" void app_main() {
#ifdef ESP_PLATFORM
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
#endif // ESP_PLATFORM
}