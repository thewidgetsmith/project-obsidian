/**
 * @file test_telemetry.cpp
 * @brief Tests for the battery telemetry conversions, status flags and the
 *        sampling/send behaviour of telemetry_poll().
 *
 * Covers the design D2 conversion order (no overflow), the flag bits, the
 * 8-sample averaging and the 10 Hz send cadence.
 */
#include "telemetry.h"

#include "config.h"
#include "protocol.h"
#include "test_mock_hal.h"
#include "unity.h"

using namespace obsidian;

// ─── Tests ───

void test_telemetry_voltage_conversion(void) {
    TEST_ASSERT_EQUAL_UINT16(7500, telemetry_voltage_mv(512));
}

void test_telemetry_current_conversion(void) {
    TEST_ASSERT_EQUAL_INT16(4882, telemetry_current_ma(612));
}

void test_telemetry_current_negative(void) {
    TEST_ASSERT_EQUAL_INT16(-4882, telemetry_current_ma(412));
}

void test_telemetry_flags_undervoltage_timeout(void) {
    TEST_ASSERT_EQUAL_UINT8(0x0B, telemetry_flags(10000, 0, true, true));
}

void test_telemetry_flags_overvoltage(void) {
    TEST_ASSERT_EQUAL_UINT8(0x04, telemetry_flags(13001, 0, false, false));
}

void test_telemetry_flags_overcurrent(void) {
    TEST_ASSERT_EQUAL_UINT8(0x10, telemetry_flags(12000, 10001, false, false));
}

void test_telemetry_flags_boundaries(void) {
    TEST_ASSERT_EQUAL_UINT8(0x00, telemetry_flags(13000, 10000, false, false));
}

void test_telemetry_flags_reserved_bits_zero(void) {
    TEST_ASSERT_EQUAL_UINT8(0, telemetry_flags(13001, 10001, true, true) & 0xE0U);
}

// ─── Task 2.2: sampling and sending ───

void test_telemetry_averages_8_samples(void) {
    hal::mock::adc_inject(CONFIG_ADC_VOLTAGE_CHANNEL, 500);
    hal::mock::adc_inject(CONFIG_ADC_CURRENT_CHANNEL, 512);

    hal::mock::set_now_ms(0);
    hal::mock::uart_tx_clear();
    telemetry_init();

    hal::mock::set_now_ms(CONFIG_TELEMETRY_PERIOD_MS);
    telemetry_poll();

    // One 10-byte TELEMETRY frame on the link UART.
    const size_t wire = PROTOCOL_FRAME_OVERHEAD + PROTOCOL_LEN_TELEMETRY;
    TEST_ASSERT_EQUAL_UINT(wire, hal::mock::uart_tx_len());

    // Decode the payload and check the converted values.
    protocol_telemetry_t t;
    protocol_decode_telemetry(hal::mock::uart_tx_data() + 3, &t); // payload follows START LEN CMD
    TEST_ASSERT_EQUAL_UINT16(7323, t.voltage_mv);
    TEST_ASSERT_EQUAL_INT16(0, t.current_ma);
}

void test_telemetry_sends_at_10hz(void) {
    hal::mock::set_now_ms(0);
    telemetry_init();

    // Poll every 1 ms for t = 1..350; record the time of each send.
    size_t sent_at[8];
    uint8_t sent_count = 0;
    size_t prev_tx_len = hal::mock::uart_tx_len();

    for (uint32_t t = 1; t <= 350; t++) {
        hal::mock::set_now_ms(t);
        telemetry_poll();
        if (hal::mock::uart_tx_len() > prev_tx_len) {
            sent_at[sent_count++] = t;
            prev_tx_len = hal::mock::uart_tx_len();
        }
    }

    // Exactly 3 frames, at t = 100, 200 and 300.
    TEST_ASSERT_EQUAL_UINT(3, sent_count);
    TEST_ASSERT_EQUAL_UINT(100, sent_at[0]);
    TEST_ASSERT_EQUAL_UINT(200, sent_at[1]);
    TEST_ASSERT_EQUAL_UINT(300, sent_at[2]);
}