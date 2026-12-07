/**
 * @file utils.cpp
 * @brief Implementation of the shared bit, clamp, format and logging helpers.
 */
#include "utils/utils.h"

#include "hal/hal.h"

namespace obsidian {
namespace utils {

// ─── Bit helpers ───

uint32_t bit_set(uint32_t value, uint8_t bit) {
    return value | (uint32_t{1} << bit);
}

uint32_t bit_clear(uint32_t value, uint8_t bit) {
    return value & ~(uint32_t{1} << bit);
}

uint32_t bit_toggle(uint32_t value, uint8_t bit) {
    return value ^ (uint32_t{1} << bit);
}

bool bit_test(uint32_t value, uint8_t bit) {
    return (value & (uint32_t{1} << bit)) != 0;
}

int32_t clamp_i32(int32_t value, int32_t lo, int32_t hi) {
    if (value < lo) {
        return lo;
    }
    if (value > hi) {
        return hi;
    }
    return value;
}

// ─── Formatters ───

size_t format_hex(uint32_t value, char* buf) {
    static const char digits[] = "0123456789ABCDEF";
    buf[0] = '0';
    buf[1] = 'x';
    for (uint8_t i = 0; i < 8; i++) {
        // Most significant nibble first.
        uint32_t shift = (uint32_t)(7 - i) * 4;
        buf[2 + i] = digits[(value >> shift) & 0xF];
    }
    buf[10] = '\0';
    return 10;
}

size_t format_u32(uint32_t value, char* buf) {
    // Write digits back-to-front into a temporary, then reverse into buf.
    char tmp[11];
    uint8_t len = 0;
    if (value == 0) {
        tmp[len++] = '0';
    }
    while (value > 0) {
        tmp[len++] = (char)('0' + (value % 10));
        value /= 10;
    }
    for (uint8_t i = 0; i < len; i++) {
        buf[i] = tmp[len - 1 - i];
    }
    buf[len] = '\0';
    return len;
}

// ─── Flash-string logging ───

void log_print_P(const char* pgm_str) {
    // Copy the flash string into a small fixed buffer (no heap), then one
    // hal::log_write. Lines are kept short per the design risk note.
    static const size_t kMaxLine = 128;
    char buf[kMaxLine];
    size_t len = 0;
    while (len < kMaxLine - 1) {
        uint8_t c = pgm_read_byte(pgm_str + len);
        if (c == 0) {
            break;
        }
        buf[len++] = (char)c;
    }
    buf[len] = '\0';
    hal::log_write(reinterpret_cast<const uint8_t*>(buf), len);
}

void log_println_P(const char* pgm_str) {
    log_print_P(pgm_str);
    static const uint8_t crlf[] = {'\r', '\n'};
    hal::log_write(crlf, sizeof(crlf));
}

void log_println(const char* ram_str) {
    size_t len = 0;
    while (ram_str[len] != '\0') {
        len++;
    }
    hal::log_write(reinterpret_cast<const uint8_t*>(ram_str), len);
    static const uint8_t crlf[] = {'\r', '\n'};
    hal::log_write(crlf, sizeof(crlf));
}

} // namespace utils
} // namespace obsidian