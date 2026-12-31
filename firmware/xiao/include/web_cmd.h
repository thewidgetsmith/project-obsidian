/**
 * @file web_cmd.h
 * @brief Web control command parser (design D2).
 *
 * Free functions in the global namespace, prefixed by module.
 *
 * To add a command:
 * - add an id before `WEB_CMD_COUNT` in `web_cmd_id_t`,
 * - add a row at the same index in `kCommands` in `web_cmd.cpp`,
 * - add a `case` in `web_ctl`'s `apply_command`.
 */
#ifndef WEB_CMD_H
#define WEB_CMD_H

#include <stddef.h>
#include <stdint.h>

#include "config.h"

// ─── Types ───

/** @brief Command ids; one per verb in the command table. */
enum web_cmd_id_t : uint8_t {
    WEB_CMD_DRIVE = 0, ///< Drive command
    WEB_CMD_STOP,      ///< Stop command
    WEB_CMD_COUNT      ///< Number of commands; not a real id
};

/** @brief Result of parsing one command frame. */
enum web_cmd_result_t : uint8_t { WEB_CMD_OK = 0, WEB_CMD_UNKNOWN = 1, WEB_CMD_BAD = 2 };

/** @brief One row of the command table. */
struct web_cmd_def_t {
    const char* verb; ///< Verb text, e.g. "D"
    uint8_t argc;     ///< Expected number of arguments
    int32_t min;      ///< Minimum argument value
    int32_t max;      ///< Maximum argument value
};

/** @brief One parsed command frame. */
struct web_cmd_t {
    web_cmd_id_t id;                       ///< Matched command id
    uint8_t argc;                          ///< Number of arguments
    int32_t args[CONFIG_WEB_CMD_MAX_ARGS]; ///< Argument values
};

// ─── Public API ───

/**
 * @brief Look up a command table row.
 * @param id Command id.
 * @return The row for `id`, or nullptr when `id >= WEB_CMD_COUNT`.
 */
const web_cmd_def_t* web_cmd_def(web_cmd_id_t id);

/**
 * @brief Parse one command frame.
 * @param text Frame text; need not be NUL-terminated.
 * @param len Length of `text` in bytes.
 * @param out Destination; written only on WEB_CMD_OK.
 * @return WEB_CMD_OK, WEB_CMD_UNKNOWN or WEB_CMD_BAD.
 */
web_cmd_result_t web_cmd_parse(const char* text, size_t len, web_cmd_t* out);

#endif // WEB_CMD_H
