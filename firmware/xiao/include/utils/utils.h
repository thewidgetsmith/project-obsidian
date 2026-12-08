/**
 * @file utils.h
 * @brief Small helpers shared across the XIAO firmware (design D4).
 *
 * Logging goes through `hal::log_write`; these helpers never call
 * `printf`. Bit helpers treat `bit >= 32` as a no-op.
 */

#ifndef UTILS_UTILS_H
#define UTILS_UTILS_H

#include <stddef.h>
#include <stdint.h>

namespace obsidian::utils {

// ─── Logging ───

/**
 * @brief Write a string to the console without a newline.
 * @param msg NUL-terminated string to write.
 */
void log_print(const char* msg);

/**
 * @brief Write a string to the console followed by a newline.
 * @param msg NUL-terminated string to write.
 */
void log_println(const char* msg);

// ─── Bit helpers ───

/**
 * @brief Set one bit of a 32-bit value.
 * @param value Pointer to the value to modify.
 * @param bit   Bit index 0..31; >= 32 is a no-op.
 */
void bit_set(uint32_t* value, uint8_t bit);

/**
 * @brief Clear one bit of a 32-bit value.
 * @param value Pointer to the value to modify.
 * @param bit   Bit index 0..31; >= 32 is a no-op.
 */
void bit_clear(uint32_t* value, uint8_t bit);

/**
 * @brief Toggle one bit of a 32-bit value.
 * @param value Pointer to the value to modify.
 * @param bit   Bit index 0..31; >= 32 is a no-op.
 */
void bit_toggle(uint32_t* value, uint8_t bit);

/**
 * @brief Test one bit of a 32-bit value.
 * @param value Value to inspect.
 * @param bit   Bit index 0..31; >= 32 always returns false.
 * @return true if the bit is set.
 */
bool bit_test(uint32_t value, uint8_t bit);

// ─── Numbers ───

/**
 * @brief Clamp a value to the inclusive range [lo, hi].
 * @param value Value to clamp.
 * @param lo    Lower bound.
 * @param hi    Upper bound.
 * @return `lo` if `value < lo`, `hi` if `value > hi`, else `value`.
 */
int32_t clamp_i32(int32_t value, int32_t lo, int32_t hi);

/**
 * @brief Format a 32-bit value as "0x" plus 8 upper-case hex digits.
 * @param value Value to format.
 * @param buf   Output buffer; must hold at least 11 bytes.
 */
void format_hex(uint32_t value, char* buf);

/**
 * @brief Format a 32-bit value as decimal text.
 * @param value Value to format.
 * @param buf   Output buffer for the NUL-terminated digits.
 * @param len   Size of `buf` in bytes.
 * @return Number of digit bytes written (excluding the NUL), or 0 if
 *         `len` is too small; `buf` is left untouched in that case.
 */
size_t format_u32(uint32_t value, char* buf, size_t len);

} // namespace obsidian::utils

#endif // UTILS_UTILS_H