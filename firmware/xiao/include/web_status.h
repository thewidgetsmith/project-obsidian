/**
 * @file web_status.h
 * @brief Status formatter for the web server (design D3).
 *
 * Free functions in the global namespace, prefixed by module.
 */
#ifndef WEB_STATUS_H
#define WEB_STATUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "link_mgr.h" // link_reason_t

// ─── Types ───

/** @brief Snapshot of the rover state to format as JSON. */
struct web_status_t {
    bool link;            ///< true when the link is up
    bool have_battery;    ///< true when battery telemetry is available
    uint16_t voltage_mv;  ///< Battery voltage in millivolts
    int16_t current_ma;   ///< Battery current in milliamps
    uint8_t flags;        ///< Status flags (PROTOCOL_FLAG_*)
    bool ctl;             ///< true when the web server may send drive commands
    link_reason_t reason; ///< Why the link is down, NONE while up
    bool ever_rx;         ///< An uplink frame arrived since boot
    uint32_t silent_ms;   ///< Time without uplink activity, 0 if none
    uint8_t peer_version; ///< Version byte of the last HELLO_ACK, 0 if none
};

// ─── Public API ───

/**
 * @brief Format a status snapshot as JSON.
 * @param s   Snapshot to format.
 * @param buf Destination buffer.
 * @param len Size of `buf` in bytes.
 * @return Number of bytes written, or 0 when the JSON did not fit (in which
 *         case `buf[0]` is set to '\0' when `len > 0`).
 */
size_t web_status_format(const web_status_t* s, char* buf, size_t len);

#endif // WEB_STATUS_H
