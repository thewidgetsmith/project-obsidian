/**
 * @file utils.cpp
 * @brief Implementation of the shared XIAO helpers (design D4).
 *
 * Compiles on the host against the mock HAL: no ESP-IDF includes.
 */

#include <array>
#include <cstddef>
#include <cstring>

#include "hal/hal.h"
#include "utils/utils.h"

namespace obsidian::utils {

// ─── Logging ───

void log_print(const char* msg) {
    const size_t len = strlen(msg);
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    hal::log_write(reinterpret_cast<const uint8_t*>(msg), len);
}

void log_println(const char* msg) {
    log_print(msg);
    log_print("\n");
}

// ─── Bit helpers ───

void bit_set(uint32_t* value, uint8_t bit) {
    if (bit >= 32) {
        return;
    }
    *value |= uint32_t{1} << bit;
}

void bit_clear(uint32_t* value, uint8_t bit) {
    if (bit >= 32) {
        return;
    }
    *value &= ~(uint32_t{1} << bit);
}

void bit_toggle(uint32_t* value, uint8_t bit) {
    if (bit >= 32) {
        return;
    }
    *value ^= uint32_t{1} << bit;
}

bool bit_test(uint32_t value, uint8_t bit) {
    if (bit >= 32) {
        return false;
    }
    return (value & (uint32_t{1} << bit)) != 0;
}

// ─── Numbers ───

int32_t clamp_i32(int32_t value, int32_t lo, int32_t hi) {
    if (value < lo) {
        return lo;
    }
    if (value > hi) {
        return hi;
    }
    return value;
}

void format_hex(uint32_t value, char* buf) {
    static constexpr std::array<char, 16> kDigits = {'0', '1', '2', '3', '4', '5', '6', '7',
                                                     '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};
    std::array<char, 11> out{};
    out.at(0) = '0';
    out.at(1) = 'x';
    for (uint8_t i = 0; i < 8; ++i) {
        out.at(2 + i) = kDigits.at((value >> ((7 - i) * 4)) & 0xF);
    }
    out.at(10) = '\0';
    for (size_t i = 0; i < out.size(); ++i) {
        buf[i] = out.at(i); // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    }
}

size_t format_u32(uint32_t value, char* buf, size_t len) {
    std::array<char, 11> tmp{}; // max 10 decimal digits + NUL
    size_t n = 0;
    uint32_t remaining = value;
    while (true) {
        tmp.at(n) = static_cast<char>('0' + (remaining % 10));
        ++n;
        remaining /= 10;
        if (remaining == 0) {
            break;
        }
    }

    if (n + 1 > len) {
        return 0;
    }
    for (size_t i = 0; i < n; ++i) {
        buf[i] = tmp.at(n - 1 - i); // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    }
    buf[n] = '\0'; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    return n;
}

} // namespace obsidian::utils