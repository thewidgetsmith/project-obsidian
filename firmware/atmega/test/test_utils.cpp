/**
 * @file test_utils.cpp
 * @brief Tests for the shared bit, clamp, format and logging helpers.
 */
#include "test_mock_hal.h"
#include "unity.h"
#include "utils/utils.h"

using namespace obsidian;

void test_utils_bit_set(void) {
    TEST_ASSERT_EQUAL_UINT32(8u, utils::bit_set(0u, 3));
    // A bit that is already set stays set.
    TEST_ASSERT_EQUAL_UINT32(0x0Fu, utils::bit_set(0x0Fu, 3));
}

void test_utils_bit_clear(void) {
    TEST_ASSERT_EQUAL_UINT32(0x0Bu, utils::bit_clear(0x0Fu, 2));
    // Clearing an unset bit leaves the value unchanged.
    TEST_ASSERT_EQUAL_UINT32(0x0Fu, utils::bit_clear(0x0Fu, 4));
}

void test_utils_bit_toggle(void) {
    TEST_ASSERT_EQUAL_UINT32(8u, utils::bit_toggle(0u, 3));
    // Toggling twice returns to the original value.
    uint32_t once = utils::bit_toggle(0x0Fu, 3);
    TEST_ASSERT_EQUAL_UINT32(0x0Fu, utils::bit_toggle(once, 3));
}

void test_utils_bit_test(void) {
    TEST_ASSERT_TRUE(utils::bit_test(0b1010u, 1));
    TEST_ASSERT_FALSE(utils::bit_test(0b1010u, 0));
}

void test_utils_bit_high_bits(void) {
    // Bit 31 proves the shift is 32-bit, not 16-bit.
    TEST_ASSERT_EQUAL_UINT32(0x80000000u, utils::bit_set(0u, 31));
    TEST_ASSERT_TRUE(utils::bit_test(0x80000000u, 31));
}

void test_utils_clamp_i32(void) {
    TEST_ASSERT_EQUAL_INT32(5, utils::clamp_i32(5, 0, 10));
    TEST_ASSERT_EQUAL_INT32(0, utils::clamp_i32(-3, 0, 10));
    TEST_ASSERT_EQUAL_INT32(10, utils::clamp_i32(42, 0, 10));
}

void test_utils_format_hex(void) {
    char buf[12];
    TEST_ASSERT_EQUAL_UINT(10, utils::format_hex(0x1A2Bu, buf));
    TEST_ASSERT_EQUAL_STRING("0x00001A2B", buf);
    utils::format_hex(0u, buf);
    TEST_ASSERT_EQUAL_STRING("0x00000000", buf);
}

void test_utils_format_u32(void) {
    char buf[12];
    utils::format_u32(0u, buf);
    TEST_ASSERT_EQUAL_STRING("0", buf);
    utils::format_u32(2u, buf);
    TEST_ASSERT_EQUAL_STRING("2", buf);
    utils::format_u32(123456u, buf);
    TEST_ASSERT_EQUAL_STRING("123456", buf);
}

void test_utils_log_print_p(void) {
    utils::log_print_P(PSTR("hi"));
    TEST_ASSERT_EQUAL_UINT(2, hal::mock::log_len());
    TEST_ASSERT_EQUAL_STRING("hi", (const char*)hal::mock::log_data());
    // Logging never touches the link UART.
    TEST_ASSERT_EQUAL_UINT(0, hal::mock::uart_tx_len());
}

void test_utils_log_println_p(void) {
    utils::log_println_P(PSTR("hi"));
    TEST_ASSERT_EQUAL_UINT(4, hal::mock::log_len());
    TEST_ASSERT_EQUAL_MEMORY("hi\r\n", hal::mock::log_data(), 4);
}
