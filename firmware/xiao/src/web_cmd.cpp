/**
 * @file web_cmd.cpp
 * @brief Web control command parser (design D2).
 */
#include <cstddef>
#include <cstdint>

#include "config.h"
#include "protocol.h"
#include "web_cmd.h"

namespace {

// ─── Command table ───

const web_cmd_def_t kCommands[WEB_CMD_COUNT] = {
    {"D", 4, PROTOCOL_DRIVE_MIN, PROTOCOL_DRIVE_MAX},
    {"S", 0, 0, 0},
};

/// Longest argument: an optional '-' plus at most 6 digits.
/// The 6-digit cap keeps the accumulator within int32_t range
/// (999999 < INT32_MAX); raising it would overflow the accumulator.
constexpr size_t kArgMaxDigits = 6;
static_assert(kArgMaxDigits == 6,
              "kArgMaxDigits must stay 6 so the accumulator stays within int32_t range");

/**
 * @brief Check that a byte is printable ASCII (0x20 to 0x7E).
 * @param c Byte to check.
 * @return true when the byte is printable ASCII.
 */
bool is_printable(uint8_t c) {
    // The bound below is the printable-ASCII limit, not a protocol frame byte.
    // rules-ok: protocol
    return c >= 0x20 && c <= 0x7E;
}

/**
 * @brief Check that every byte of a token is an uppercase letter.
 * @param tok Token text; need not be NUL-terminated.
 * @param len Length of `tok` in bytes.
 * @return true when every byte is 'A' to 'Z'.
 */
bool all_upper_letters(const char* tok, size_t len) {
    for (size_t i = 0; i < len; i++) {
        auto c =
            static_cast<uint8_t>(tok[i]); // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        if (c < 'A' || c > 'Z') {
            return false;
        }
    }
    return true;
}

/**
 * @brief Length of a NUL-terminated string.
 * @param s String to measure.
 * @return Number of bytes before the NUL.
 */
size_t str_len(const char* s) {
    size_t n = 0;
    while (s[n] != '\0') { // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        n++;
    }
    return n;
}

/**
 * @brief Check that two tokens have equal text.
 * @param a First token; need not be NUL-terminated.
 * @param a_len Length of `a` in bytes.
 * @param b Second token; need not be NUL-terminated.
 * @param b_len Length of `b` in bytes.
 * @return true when both tokens have the same bytes.
 */
bool same_token(const char* a, size_t a_len, const char* b, size_t b_len) {
    if (a_len != b_len) {
        return false;
    }
    for (size_t i = 0; i < a_len; i++) {
        if (a[i] != b[i]) { // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
            return false;
        }
    }
    return true;
}

/**
 * @brief Parse one argument token.
 * @param tok Token text; need not be NUL-terminated.
 * @param len Length of `tok` in bytes.
 * @param min Minimum allowed value.
 * @param max Maximum allowed value.
 * @param out Destination value; written only on success.
 * @return true when the token is a number within [min, max].
 */
bool parse_arg(const char* tok, size_t len, int32_t min, int32_t max, int32_t* out) {
    size_t i = 0;
    bool negative = false;
    if (len > 0 && tok[0] == '-') { // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        negative = true;
        i = 1;
    }
    size_t digits = len - i;
    if (digits < 1 || digits > kArgMaxDigits) {
        return false;
    }
    int32_t value = 0;
    for (; i < len; i++) {
        auto c =
            static_cast<uint8_t>(tok[i]); // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        if (c < '0' || c > '9') {
            return false;
        }
        value = value * 10 + static_cast<int32_t>(c - '0');
    }
    if (negative) {
        value = -value;
    }
    if (value < min || value > max) {
        return false;
    }
    *out = value;
    return true;
}

/**
 * @brief Trim leading spaces and trailing spaces/CR/LF from a frame.
 * @param text Frame text; need not be NUL-terminated.
 * @param len Length of `text` in bytes.
 * @param start Set to the first byte after leading spaces.
 * @param end Set to one past the last kept byte.
 */
void trim_frame(const char* text, size_t len, size_t* start, size_t* end) {
    *start = 0;
    while (*start < len &&
           text[*start] == ' ') { // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        (*start)++;
    }
    *end = len;
    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    while (*end > *start &&
           (text[*end - 1] == ' ' || text[*end - 1] == '\r' || text[*end - 1] == '\n')) {
        (*end)--;
    }
    // NOLINTEND(cppcoreguidelines-pro-bounds-pointer-arithmetic)
}

/**
 * @brief Split a trimmed frame on runs of spaces into tokens.
 * @param text Frame text; need not be NUL-terminated.
 * @param start First byte of the trimmed frame.
 * @param end One past the last byte of the trimmed frame.
 * @param tok Token start offsets, relative to `text`.
 * @param tok_len Token lengths.
 * @param max_tokens Capacity of `tok` and `tok_len`.
 * @param ntok Set to the number of tokens found.
 * @return true when the frame holds at most `max_tokens` tokens.
 */
bool split_tokens(const char* text, size_t start, size_t end, const char** tok, size_t* tok_len,
                  size_t max_tokens, size_t* ntok) {
    *ntok = 0;
    size_t i = start;
    while (i < end) {
        while (i < end &&
               text[i] == ' ') { // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
            i++;
        }
        size_t tok_start = i;
        while (i < end &&
               text[i] != ' ') { // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
            i++;
        }
        if (i == tok_start) {
            continue;
        }
        if (*ntok >= max_tokens) {
            return false;
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        tok[*ntok] = &text[tok_start];
        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        tok_len[*ntok] = i - tok_start;
        (*ntok)++;
    }
    return true;
}

/**
 * @brief Find the command row whose verb matches a token exactly.
 * @param verb Verb token; need not be NUL-terminated.
 * @param verb_len Length of `verb` in bytes.
 * @return The matching row, or nullptr when no row matches.
 */
const web_cmd_def_t* find_def(const char* verb, size_t verb_len) {
    // NOLINTNEXTLINE(modernize-loop-convert)
    for (uint8_t id = 0; id < WEB_CMD_COUNT; id++) {
        const web_cmd_def_t* row = &kCommands[id];
        if (same_token(row->verb, str_len(row->verb), verb, verb_len)) {
            return row;
        }
    }
    return nullptr;
}

/**
 * @brief Parse every argument of a matched command.
 * @param def Matched command row.
 * @param tok Token start offsets, relative to `text`.
 * @param tok_len Token lengths.
 * @param parsed Destination command; written only on success.
 * @return true when every argument is a number within the row's range.
 */
bool parse_args(const web_cmd_def_t* def, const char** tok, const size_t* tok_len,
                web_cmd_t* parsed) {
    for (uint8_t a = 0; a < def->argc; a++) {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        if (!parse_arg(tok[a + 1], tok_len[a + 1], def->min, def->max, &parsed->args[a])) {
            return false;
        }
    }
    return true;
}

} // namespace

// ─── Public API ───

const web_cmd_def_t* web_cmd_def(web_cmd_id_t id) {
    if (id >= WEB_CMD_COUNT) {
        return nullptr;
    }
    return &kCommands[id];
}

web_cmd_result_t web_cmd_parse(const char* text, size_t len, web_cmd_t* out) {
    if (len == 0 || len > CONFIG_WEB_CMD_MAX_LEN) {
        return WEB_CMD_BAD;
    }

    size_t start = 0;
    size_t end = 0;
    trim_frame(text, len, &start, &end);
    if (end == start) {
        return WEB_CMD_BAD;
    }

    for (size_t i = start; i < end; i++) {
        if (!is_printable(static_cast<uint8_t>(
                text[i]))) { // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
            return WEB_CMD_BAD;
        }
    }

    constexpr size_t kMaxTokens = 1 + CONFIG_WEB_CMD_MAX_ARGS;
    const char* tok[kMaxTokens];
    size_t tok_len[kMaxTokens];
    size_t ntok = 0;
    if (!split_tokens(text, start, end, tok, tok_len, kMaxTokens, &ntok) || ntok == 0) {
        return WEB_CMD_BAD;
    }

    if (tok_len[0] > CONFIG_WEB_CMD_VERB_MAX || !all_upper_letters(tok[0], tok_len[0])) {
        return WEB_CMD_BAD;
    }

    const web_cmd_def_t* def = find_def(tok[0], tok_len[0]);
    if (def == nullptr) {
        return WEB_CMD_UNKNOWN;
    }

    if (ntok - 1 != def->argc) {
        return WEB_CMD_BAD;
    }

    web_cmd_t parsed{};
    parsed.id = static_cast<web_cmd_id_t>(def - kCommands);
    parsed.argc = def->argc;
    if (!parse_args(def, tok, tok_len, &parsed)) {
        return WEB_CMD_BAD;
    }

    *out = parsed;
    return WEB_CMD_OK;
}
