/**
 * @file captive_dns.cpp
 * @brief Captive-portal DNS reply builder and service (designs D2, D4).
 *
 * Compiles on the host against the mock HAL and the network mock: no
 * ESP-IDF includes. The ESP-IDF calls live behind the `captive_dns_idf_*`
 * adapter API.
 */
#include "captive_dns.h"

#include "captive_dns_idf.h"
#include "config.h"
#include "hal/hal.h"
#include "utils/utils.h"

using namespace obsidian;

// ─── Module state ───

namespace {

bool g_started = false;               ///< Service started successfully
uint32_t g_replies = 0;               ///< Replies sent since init
uint8_t g_query[CONFIG_DNS_BUF_SIZE]; ///< Query receive buffer
uint8_t g_reply[CONFIG_DNS_BUF_SIZE]; ///< Reply send buffer

} // namespace

// ─── Service ───

bool captive_dns_init() {
    g_started = false;
    g_replies = 0;

    if (!captive_dns_idf_start(CONFIG_CAPTIVE_PORTAL_URI)) {
        utils::log_println("dns: captive portal failed");
        return false;
    }

    utils::log_print("dns: captive portal on ");
    utils::log_println(CONFIG_WIFI_AP_IP_STR);

    g_started = true;
    return true;
}

void captive_dns_poll() {
    if (!g_started) {
        return;
    }

    for (int i = 0; i < CONFIG_DNS_MAX_PER_POLL; i++) {
        uint32_t peer_ip = 0;
        uint16_t peer_port = 0;
        const size_t n = captive_dns_idf_recv(g_query, sizeof(g_query), &peer_ip, &peer_port);
        if (n == 0) {
            break;
        }
        const size_t r =
            captive_dns_build_reply(g_query, n, CONFIG_WIFI_AP_IP_U32, g_reply, sizeof(g_reply));
        if (r > 0 && captive_dns_idf_send(g_reply, r, peer_ip, peer_port)) {
            g_replies++;
        }
    }
}

uint32_t captive_dns_reply_count() {
    return g_replies;
}

// ─── Reply builder ───

size_t captive_dns_build_reply(const uint8_t* query, size_t qlen, uint32_t ip, uint8_t* out,
                               size_t out_len) {
    // 1. Minimum header size and maximum packet size.
    if (qlen < 12 || qlen > CONFIG_DNS_BUF_SIZE) {
        return 0;
    }

    // 2. Header: must be a query (QR = 0) with opcode 0 and QDCOUNT 1.
    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    if ((query[2] & 0x80) != 0 || ((query[2] >> 3) & 0x0F) != 0) {
        return 0;
    }
    if (((uint16_t)query[4] << 8 | query[5]) != 1) {
        return 0;
    }

    // 3. QNAME from offset 12: length-prefixed labels ending with 0.
    size_t off = 12;
    size_t name_len = 0;
    for (;;) {
        if (off >= qlen) {
            return 0; // name runs past the packet
        }
        uint8_t n = query[off];
        if (n == 0) {
            off++;
            name_len++; // count the final zero with the length bytes and labels
            break;
        }
        if ((n & 0xC0) != 0 || n > 63) {
            return 0; // compression pointer or over-long label
        }
        if (off + 1 + n > qlen) {
            return 0; // label runs past the packet
        }
        name_len += 1 + n;
        off += 1 + n;
    }
    if (name_len > 255) {
        return 0;
    }

    // 4. QTYPE and QCLASS must fit; answer only A/IN queries.
    if (off + 4 > qlen) {
        return 0;
    }
    size_t qend = off + 4;
    uint16_t qtype = (uint16_t)query[off] << 8 | query[off + 1];
    uint16_t qclass = (uint16_t)query[off + 2] << 8 | query[off + 3];
    // NOLINTEND(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    bool answer = (qtype == 1 && qclass == 1);

    // 5. Reply size: header + question, plus the answer record when answering.
    size_t size = qend + (answer ? 16 : 0);
    if (size > out_len) {
        return 0;
    }

    // 6. Header and question.
    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    out[0] = query[0];
    out[1] = query[1];
    out[2] = (uint8_t)(0x84 | (query[2] & 0x01)); // QR, AA, RD copied
    out[3] = 0x00;
    out[4] = 0x00;
    out[5] = 0x01; // QDCOUNT 1
    out[6] = 0x00;
    out[7] = answer ? 0x01 : 0x00; // ANCOUNT
    out[8] = 0x00;
    out[9] = 0x00; // NSCOUNT 0
    out[10] = 0x00;
    out[11] = 0x00; // ARCOUNT 0
    for (size_t i = 12; i < qend; i++) {
        out[i] = query[i];
    }

    // 7. Answer record: pointer to the name, type A, class IN, TTL, ip.
    if (answer) {
        size_t a = qend;
        out[a++] = 0xC0;
        out[a++] = 0x0C; // pointer to the name at offset 12
        out[a++] = 0x00;
        out[a++] = 0x01; // QTYPE A
        out[a++] = 0x00;
        out[a++] = 0x01; // QCLASS IN
        out[a++] = (uint8_t)(CONFIG_DNS_TTL_S >> 24);
        out[a++] = (uint8_t)(CONFIG_DNS_TTL_S >> 16);
        out[a++] = (uint8_t)(CONFIG_DNS_TTL_S >> 8);
        out[a++] = (uint8_t)(CONFIG_DNS_TTL_S);
        out[a++] = 0x00;
        out[a++] = 0x04; // RDLENGTH 4
        out[a++] = (uint8_t)(ip >> 24);
        out[a++] = (uint8_t)(ip >> 16);
        out[a++] = (uint8_t)(ip >> 8);
        out[a++] = (uint8_t)(ip);
    }
    // NOLINTEND(cppcoreguidelines-pro-bounds-pointer-arithmetic)

    // 8. Done.
    return size;
}
