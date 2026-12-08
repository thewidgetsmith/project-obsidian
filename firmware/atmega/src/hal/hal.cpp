/**
 * @file hal.cpp
 * @brief Real Arduino HAL implementation for the ATmega328P.
 *
 * All Arduino-dependent code is guarded by `#ifndef UNIT_TEST` so the host
 * unit tests link the mock (test/test_mock_hal.cpp) instead. This file is
 * parsed by cppcheck, so it must be syntactically valid C++.
 */
#include "hal/hal.h"
#include "config.h"
#include <stdint.h>

#ifndef UNIT_TEST
#include <Arduino.h>
#include <SoftwareSerial.h>

namespace obsidian {
namespace hal {

// ─── Time ───

uint32_t now_ms() {
    return millis();
}

void delay_ms(uint32_t ms) {
    delay(ms);
}

// ─── GPIO ───

void gpio_init(uint8_t pin, PinDir dir) {
    pinMode(pin, dir == PinDir::Output ? OUTPUT : INPUT);
}

void gpio_write(uint8_t pin, bool level) {
    digitalWrite(pin, level ? HIGH : LOW);
}

bool gpio_read(uint8_t pin) {
    return digitalRead(pin) == HIGH;
}

// ─── ADC ───

uint16_t adc_read(uint8_t channel) {
    return analogRead(A0 + channel);
}

// ─── UART ───

void uart_init(uint32_t baud) {
    Serial.begin(baud);
}

size_t uart_write(const uint8_t* data, size_t len) {
    return Serial.write(data, len);
}

size_t uart_read(uint8_t* buf, size_t len, uint32_t timeout_ms) {
    size_t got = 0;
    if (timeout_ms == 0) {
        // Non-blocking: return whatever is ready now, never wait.
        while (Serial.available() && got < len) {
            buf[got++] = static_cast<uint8_t>(Serial.read());
        }
        return got;
    }
    uint32_t start = millis();
    while (got < len && (millis() - start) < timeout_ms) {
        while (Serial.available() && got < len) {
            buf[got++] = static_cast<uint8_t>(Serial.read());
        }
    }
    return got;
}

// ─── Log ───

static SoftwareSerial log_port(CONFIG_LOG_RX_PIN, CONFIG_LOG_TX_PIN);

void log_init(uint32_t baud) {
    log_port.begin(baud);
    log_port.stopListening();
}

void log_write(const uint8_t* data, size_t len) {
    log_port.write(data, len);
}

} // namespace hal
} // namespace obsidian
#endif // UNIT_TEST