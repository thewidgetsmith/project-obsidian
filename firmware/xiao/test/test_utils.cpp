/**
 * @file test_utils.cpp
 * @brief Tests for the shared XIAO helpers (design D7, spec xiao-runtime).
 */

#include <string.h>
#include <unity.h>

#include "test_mock_hal.h"
#include "utils/utils.h"

// ─── Logging ───

void test_utils_log_print_no_newline() {
    obsidian::utils::log_print("a: ");
    obsidian::utils::log_println("OK");
    TEST_ASSERT_EQUAL_UINT(6, obsidian::hal::mock::log_len());
    TEST_ASSERT_EQUAL_MEMORY("a: OK\n", obsidian::hal::mock::log_data(), 6);
}

void test_utils_log_println_appends_newline() {
    obsidian::utils::log_println("hi");
    TEST_ASSERT_EQUAL_UINT(3, obsidian::hal::mock::log_len());
    TEST_ASSERT_EQUAL_MEMORY("hi\n", obsidian::hal::mock::log_data(), 3);
}

// ─── Bit helpers ───

void test_utils_bit_set() {
    uint32_t v = 0;
    obsidian::utils::bit_set(&v, 3);
    TEST_ASSERT_EQUAL_UINT32(0x8, v);
    obsidian::utils::bit_set(&v, 3);
    TEST_ASSERT_EQUAL_UINT32(0x8, v);
}

void test_utils_bit_clear() {
    uint32_t v = 0xFF;
    obsidian::utils::bit_clear(&v, 0);
    TEST_ASSERT_EQUAL_UINT32(0xFE, v);
    obsidian::utils::bit_clear(&v, 0);
    TEST_ASSERT_EQUAL_UINT32(0xFE, v);
}

void test_utils_bit_toggle() {
    uint32_t v = 0;
    obsidian::utils::bit_toggle(&v, 7);
    TEST_ASSERT_EQUAL_UINT32(0x80, v);
    obsidian::utils::bit_toggle(&v, 7);
    TEST_ASSERT_EQUAL_UINT32(0, v);
}

void test_utils_bit_test() {
    uint32_t v = 0x80000000;
    TEST_ASSERT_TRUE(obsidian::utils::bit_test(v, 31));
    TEST_ASSERT_FALSE(obsidian::utils::bit_test(v, 0));
}

void test_utils_bit_out_of_range() {
    uint32_t v = 0xFFFFFFFF;
    obsidian::utils::bit_set(&v, 32);
    obsidian::utils::bit_clear(&v, 32);
    obsidian::utils::bit_toggle(&v, 32);
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFF, v);
    TEST_ASSERT_FALSE(obsidian::utils::bit_test(v, 32));
}

// ─── Numbers ───

void test_utils_clamp_i32() {
    TEST_ASSERT_EQUAL_INT(1000, obsidian::utils::clamp_i32(5000, -1000, 1000));
    TEST_ASSERT_EQUAL_INT(-1000, obsidian::utils::clamp_i32(-5000, -1000, 1000));
    TEST_ASSERT_EQUAL_INT(42, obsidian::utils::clamp_i32(42, -1000, 1000));
}

void test_utils_format_hex() {
    char buf[11];
    obsidian::utils::format_hex(0x1A2B, buf);
    TEST_ASSERT_EQUAL_STRING("0x00001A2B", buf);
    obsidian::utils::format_hex(0xFFFFFFFF, buf);
    TEST_ASSERT_EQUAL_STRING("0xFFFFFFFF", buf);
}

void test_utils_format_u32() {
    char buf[11];
    TEST_ASSERT_EQUAL_UINT(10, obsidian::utils::format_u32(4294967295U, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("4294967295", buf);
    TEST_ASSERT_EQUAL_UINT(1, obsidian::utils::format_u32(0, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("0", buf);
}

void test_utils_format_u32_short_buffer() {
    char buf[4];
    buf[0] = 'X';
    TEST_ASSERT_EQUAL_UINT(0, obsidian::utils::format_u32(12345, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_CHAR('X', buf[0]);
}