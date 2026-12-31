/**
 * @file captive_dns.cpp
 * @brief Captive-portal DNS reply builder (design D2).
 */
#include "captive_dns.h"

#include "config.h"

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
