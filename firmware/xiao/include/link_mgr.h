/**
 * @file link_mgr.h
 * @brief Link manager: keeps the UART link to the ATmega alive and tracks
 *        its state (design D2).
 *
 * Free functions in the global namespace, prefixed by module.
 */
#ifndef LINK_MGR_H
#define LINK_MGR_H

#include <stdbool.h>
#include <stdint.h>

#include "protocol.h"

// ─── Types ───

/** @brief Last received battery telemetry. */
struct link_battery_t {
    uint16_t voltage_mv; ///< Battery voltage in millivolts
    int16_t current_ma;  ///< Battery current in milliamps
    uint8_t flags;       ///< Status flags (PROTOCOL_FLAG_*)
    bool stale;          ///< true when the link is down and the values are old
};

// ─── Public API ───

/**
 * @brief Initialize the link manager: initialize the transport and reset all
 *        link state.
 * @return uart_if_init()'s result.
 */
bool link_mgr_init();

/**
 * @brief Run one link manager cycle: process received frames, update the
 *        link status, retry HELLO while down and send DRIVE ticks.
 *
 * Never blocks.
 */
void link_mgr_poll();

/**
 * @brief Store the drive command sent by the next DRIVE tick.
 * @param thrust Thrust component, clamped to ±1000.
 * @param strafe Strafe component, clamped to ±1000.
 * @param yaw    Yaw component, clamped to ±1000.
 * @param gimbal Gimbal component, clamped to ±1000.
 */
void link_mgr_set_drive(int16_t thrust, int16_t strafe, int16_t yaw, int16_t gimbal);

/**
 * @brief Send a STOP frame immediately and zero the stored drive.
 */
void link_mgr_send_stop();

/**
 * @brief Whether the link is currently up.
 * @return true when the ATmega answered within CONFIG_LINK_WATCHDOG_MS and
 *         reported no version mismatch.
 */
bool link_mgr_is_up();

/**
 * @brief Copy the last received battery telemetry.
 * @param out Destination for the telemetry; untouched when returning false.
 * @return false when no TELEMETRY frame was received since link_mgr_init().
 */
bool link_mgr_get_battery(link_battery_t* out);

#endif // LINK_MGR_H