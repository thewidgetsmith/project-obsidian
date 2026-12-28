/**
 * @file web_server.h
 * @brief Web server module: HTTP status endpoint (design D5).
 *
 * Free functions in the global namespace, prefixed by module.
 */
#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <stdbool.h>
#include <stddef.h>

// ─── Public API ───

/**
 * @brief Start the web server and publish the initial status snapshot.
 * @return true on success, false on adapter failure.
 */
bool web_server_init();

/**
 * @brief Run one web server cycle: publish a new status snapshot when due.
 *
 * Main loop only. Never blocks.
 */
void web_server_poll();

/**
 * @brief Format the current status snapshot as JSON.
 * @param ctl true when the web server may send drive commands.
 * @param buf Destination buffer.
 * @param len Size of `buf` in bytes.
 * @return Number of bytes written, or 0 when the JSON did not fit.
 */
size_t web_server_status_json(bool ctl, char* buf, size_t len);

#endif // WEB_SERVER_H