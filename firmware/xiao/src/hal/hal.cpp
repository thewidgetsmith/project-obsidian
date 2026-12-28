/**
 * @file hal.cpp
 * @brief Real hardware abstraction layer for the XIAO ESP32-S3.
 *
 * Every ESP-IDF include and use lives inside `#ifdef ESP_PLATFORM`
 * (design D8). Host tests link a mock instead of this file.
 */

#include "hal/hal.h"

#include "config.h"

#ifdef ESP_PLATFORM
#include <stdio.h>

#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char* TAG = "hal";
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;

namespace obsidian::hal {

uint32_t now_ms() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000);
}

void delay_ms(uint32_t ms) {
    TickType_t t = pdMS_TO_TICKS(ms);
    vTaskDelay(t > 0 ? t : 1);
}

void log_write(const uint8_t* data, size_t len) {
    fwrite(data, 1, len, stdout);
    fflush(stdout);
}

bool uart_init(uint32_t baud) {
    uart_config_t cfg = {};
    cfg.baud_rate = static_cast<int>(baud);
    cfg.data_bits = UART_DATA_8_BITS;
    cfg.parity = UART_PARITY_DISABLE;
    cfg.stop_bits = UART_STOP_BITS_1;
    cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    cfg.source_clk = UART_SCLK_DEFAULT;

    const uart_port_t port = static_cast<uart_port_t>(CONFIG_UART_PORT);
    if (uart_param_config(port, &cfg) != ESP_OK) {
        ESP_LOGE(TAG, "uart_param_config failed");
        return false;
    }
    if (uart_set_pin(port, CONFIG_UART_TX_PIN, CONFIG_UART_RX_PIN, UART_PIN_NO_CHANGE,
                     UART_PIN_NO_CHANGE) != ESP_OK) {
        ESP_LOGE(TAG, "uart_set_pin failed");
        return false;
    }
    if (uart_driver_install(port, CONFIG_UART_RX_BUF_SIZE, CONFIG_UART_TX_BUF_SIZE, 0, nullptr,
                            0) != ESP_OK) {
        ESP_LOGE(TAG, "uart_driver_install failed");
        return false;
    }
    return true;
}

size_t uart_write(const uint8_t* data, size_t len) {
    const uart_port_t port = static_cast<uart_port_t>(CONFIG_UART_PORT);
    size_t free_space = 0;
    if (uart_get_tx_buffer_free_size(port, &free_space) != ESP_OK) {
        ESP_LOGE(TAG, "uart_get_tx_buffer_free_size failed");
        return 0;
    }
    size_t n = (len < free_space) ? len : free_space;
    int written = uart_write_bytes(port, data, n);
    if (written < 0) {
        ESP_LOGE(TAG, "uart_write_bytes failed");
        return 0;
    }
    return static_cast<size_t>(written);
}

size_t uart_read(uint8_t* buf, size_t len, uint32_t timeout_ms) {
    const uart_port_t port = static_cast<uart_port_t>(CONFIG_UART_PORT);
    int n = uart_read_bytes(port, buf, len, pdMS_TO_TICKS(timeout_ms));
    if (n < 0) {
        ESP_LOGE(TAG, "uart_read_bytes failed");
        return 0;
    }
    return static_cast<size_t>(n);
}

void critical_enter() {
    taskENTER_CRITICAL(&s_mux);
}

void critical_exit() {
    taskEXIT_CRITICAL(&s_mux);
}

} // namespace obsidian::hal

#endif // ESP_PLATFORM