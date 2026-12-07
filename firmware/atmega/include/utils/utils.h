/**
 * @file utils.h
 * @brief Shared bit, clamp, format and flash-string logging helpers.
 *
 * Free functions in `obsidian::utils`. No heap, no floating point, no `std::`.
 * Bit helpers take a `uint32_t` value and a bit index 0..31 and shift with
 * `uint32_t{1} << bit` because `int` is 16 bits on AVR.
 */
#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdint.h>

#ifdef UNIT_TEST
// Host build: PSTR and pgm_read_byte are plain memory reads.
#define PSTR(s) (s)
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#else
#include <avr/pgmspace.h>
#endif

namespace obsidian {
namespace utils {

// ─── Bit helpers ───

/**
 * @brief Set one bit in a 32-bit value.
 * @param value Value to modify.
 * @param bit   Bit index, 0..31.
 * @return `value` with `bit` set.
 */
uint32_t bit_set(uint32_t value, uint8_t bit);

/**
 * @brief Clear one bit in a 32-bit value.
 * @param value Value to modify.
 * @param bit   Bit index, 0..31.
 * @return `value` with `bit` cleared.
 */
uint32_t bit_clear(uint32_t value, uint8_t bit);

/**
 * @brief Toggle one bit in a 32-bit value.
 * @param value Value to modify.
 * @param bit   Bit index, 0..31.
 * @return `value` with `bit` toggled.
 */
uint32_t bit_toggle(uint32_t value, uint8_t bit);

/**
 * @brief Test whether one bit is set.
 * @param value Value to inspect.
 * @param bit   Bit index, 0..31.
 * @return true when `bit` is set.
 */
bool bit_test(uint32_t value, uint8_t bit);

/**
 * @brief Clamp a signed 32-bit value to an inclusive range.
 * @param value Value to clamp.
 * @param lo    Lower bound.
 * @param hi    Upper bound.
 * @return `lo` when `value < lo`, `hi` when `value > hi`, else `value`.
 */
int32_t clamp_i32(int32_t value, int32_t lo, int32_t hi);

// ─── Formatters ───

/**
 * @brief Format a 32-bit value as `0x` followed by 8 upper-case hex digits.
 * @param value Value to format.
 * @param buf   Destination; NUL-terminated, at least 11 bytes.
 * @return Number of characters written, excluding the NUL.
 */
size_t format_hex(uint32_t value, char* buf);

/**
 * @brief Format a 32-bit value as unsigned decimal.
 * @param value Value to format.
 * @param buf   Destination; NUL-terminated, at least 11 bytes.
 * @return Number of characters written, excluding the NUL.
 */
size_t format_u32(uint32_t value, char* buf);

// ─── Flash-string logging ───

/**
 * @brief Write a flash-resident string to the debug log port, no line ending.
 * @param pgm_str Program-memory string (use PSTR on AVR).
 */
void log_print_P(const char* pgm_str);

/**
 * @brief Write a flash-resident string to the debug log port, then CRLF.
 * @param pgm_str Program-memory string (use PSTR on AVR).
 */
void log_println_P(const char* pgm_str);

/**
 * @brief Write a RAM string to the debug log port, then CRLF.
 *
 * Avoid for literals — prefer log_println_P so the text stays in flash.
 * @param ram_str NUL-terminated string in RAM.
 */
void log_println(const char* ram_str);

} // namespace utils
} // namespace obsidian

#endif // UTILS_H