/**
 * @file app.cpp
 * @brief Application boot sequence and main loop (design D6).
 *
 * Compiles on the host against the mock HAL: no ESP-IDF includes.
 */

#include "app.h"
#include "captive_dns.h"
#include "link_mgr.h"
#include "web_server.h"
#include "wifi_mgr.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "utils/utils.h"

namespace {

constexpr size_t kSummaryBufSize = 64;

// "XIAO firmware initialized — " with U+2014 (em dash) before the count.
constexpr char kSummaryPrefix[] = "XIAO firmware initialized \xE2\x80\x94 ";
constexpr char kSummaryOk[] = "all subsystems ready";
constexpr char kSummaryFailedSuffix[] = " subsystem(s) FAILED";

// ─── Copy helpers ───

// Copy `src` into `buf` at offset `offset`; returns the new offset.
size_t append(char* buf, size_t offset, const char* src, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        buf[offset + i] = src[i]; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    }
    return offset + n;
}

void terminate(char* buf, size_t offset) {
    buf[offset] = '\0'; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
}

} // namespace

// ─── Summary ───

size_t app_format_summary(uint8_t failures, char* buf, size_t len) {
    if (len == 0) {
        return 0;
    }

    const size_t prefix_len = strlen(kSummaryPrefix);

    if (failures == 0) {
        const size_t ok_len = strlen(kSummaryOk);
        if (prefix_len + ok_len + 1 > len) {
            terminate(buf, 0);
            return 0;
        }
        size_t offset = append(buf, 0, kSummaryPrefix, prefix_len);
        offset = append(buf, offset, kSummaryOk, ok_len);
        terminate(buf, offset);
        return offset;
    }

    char digits[11];
    const size_t digits_len = obsidian::utils::format_u32(failures, digits, sizeof(digits));
    if (digits_len == 0) {
        terminate(buf, 0);
        return 0;
    }

    const size_t suffix_len = strlen(kSummaryFailedSuffix);
    if (prefix_len + digits_len + suffix_len + 1 > len) {
        terminate(buf, 0);
        return 0;
    }
    size_t offset = append(buf, 0, kSummaryPrefix, prefix_len);
    offset = append(buf, offset, digits, digits_len);
    offset = append(buf, offset, kSummaryFailedSuffix, suffix_len);
    terminate(buf, offset);
    return offset;
}

// ─── Lifecycle ───

bool app_init() {
    obsidian::utils::log_println("XIAO firmware starting");

    uint8_t failures = 0;

    const bool wifi_ok = wifi_mgr_init();
    obsidian::utils::log_print("wifi_mgr: ");
    obsidian::utils::log_println(wifi_ok ? "OK" : "FAIL");
    if (!wifi_ok) {
        ++failures;
    }

    const bool link_ok = link_mgr_init();
    obsidian::utils::log_print("link_mgr: ");
    obsidian::utils::log_println(link_ok ? "OK" : "FAIL");
    if (!link_ok) {
        ++failures;
    }

    const bool web_ok = web_server_init();
    obsidian::utils::log_print("web_server: ");
    obsidian::utils::log_println(web_ok ? "OK" : "FAIL");
    if (!web_ok) {
        ++failures;
    }

    const bool dns_ok = captive_dns_init();
    obsidian::utils::log_print("captive_dns: ");
    obsidian::utils::log_println(dns_ok ? "OK" : "FAIL");
    if (!dns_ok) {
        ++failures;
    }

    char line[kSummaryBufSize];
    app_format_summary(failures, line, kSummaryBufSize);
    obsidian::utils::log_println(line);

    return failures == 0;
}

void app_loop_once() {
    wifi_mgr_poll();
    web_server_poll();
    link_mgr_poll();
    captive_dns_poll();
}
