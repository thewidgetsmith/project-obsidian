/**
 * @file web_status.cpp
 * @brief Status formatter for the web server (design D3).
 */
#include <cstdio>
#include <cstring>

#include "config.h"
#include "protocol.h"
#include "web_status.h"

size_t web_status_format(const web_status_t* s, char* buf, size_t len) {
    char mv[8];
    char ma[8];
    char flags[8];
    char detail[64];

    if (s->have_battery) {
        (void)std::snprintf(mv, sizeof(mv), "%u", (unsigned)s->voltage_mv);
        (void)std::snprintf(ma, sizeof(ma), "%d", (int)s->current_ma);
        (void)std::snprintf(flags, sizeof(flags), "%u", (unsigned)s->flags);
    } else {
        (void)std::strncpy(mv, "null", sizeof(mv));
        (void)std::strncpy(ma, "null", sizeof(ma));
        (void)std::strncpy(flags, "null", sizeof(flags));
    }

    switch (s->reason) {
        case LINK_REASON_NO_REPLY:
            if (s->ever_rx) {
                (void)std::snprintf(detail, sizeof(detail), "motor controller silent for %lu ms",
                                    (unsigned long)s->silent_ms);
            } else {
                (void)std::strncpy(detail, "no reply from motor controller since boot",
                                   sizeof(detail));
            }
            break;
        case LINK_REASON_VERSION_MISMATCH:
            (void)std::snprintf(detail, sizeof(detail), "motor controller protocol v%u, XIAO v%u",
                                (unsigned)s->peer_version, (unsigned)PROTOCOL_VERSION);
            break;
        case LINK_REASON_NONE:
        default:
            detail[0] = '\0';
            break;
    }

    const char* err = "";
    if (s->reason == LINK_REASON_NO_REPLY) {
        err = "link_down";
    } else if (s->reason == LINK_REASON_VERSION_MISMATCH) {
        err = "link_version";
    }

    const int n = std::snprintf(buf, len,
                                "{\"v\":%d,\"link\":%s,\"mv\":%s,\"ma\":%s,\"flags\":%s,"
                                "\"ctl\":%s,\"err\":\"%s\",\"err_detail\":\"%s\"}",
                                CONFIG_WEB_API_VERSION, s->link ? "true" : "false", mv, ma, flags,
                                s->ctl ? "true" : "false", err, detail);

    if (n < 0 || static_cast<size_t>(n) >= len) {
        if (len > 0) {
            buf[0] = '\0'; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        }
        return 0;
    }
    return static_cast<size_t>(n);
}
