# Design

## Context

Requires `add-web-control` (archived first). From it and earlier changes: the
adapter pattern and network mock (`test/test_mock_net.h`, namespace
`mock_net`); `wifi_mgr` (the soft-AP netif is ESP-IDF's default, key
`"WIFI_AP_DEF"`, address 192.168.4.1); `src/web_server_idf.cpp` (file-static
`httpd_handle_t s_server`, `web_server_idf_start`); `app.cpp`, whose
`app_init()` ends with the `web_server` block and whose `app_loop_once()` is
`wifi_mgr_poll(); web_server_poll(); link_mgr_poll();`. ESP-IDF 6.1: lwIP
sockets, `esp_netif_dhcps_option` and `ESP_NETIF_CAPTIVEPORTAL_URI` (option
114) are part of it; its `examples/protocols/http_server/captive_portal`
shows the DHCP and 404 calls (its DNS server is not reused: it runs its own
task). Layout rules: `docs/reference/layout-xiao.md`.

Part 4 of 5 of roadmap 004.

## Goals / Non-Goals

**Goals:**
- Every byte of the DNS reply host-tested.
- No task of our own: the DNS socket is polled from the main loop.

**Non-Goals:**
- A general DNS server: no recursion, no records other than the one `A`
  answer, no TCP.
- Detecting which OS a probe comes from: every unknown path redirects.

## Decisions

### D1. Configuration — `firmware/xiao/include/config.h`

New section `// ─── Captive portal ───` after "Web control":

```cpp
#define CONFIG_WIFI_AP_IP_U32 0xC0A80401u                ///< 192.168.4.1, ESP-IDF's default soft-AP address
#define CONFIG_WIFI_AP_IP_STR "192.168.4.1"              ///< The same address as text
#define CONFIG_CAPTIVE_PORTAL_URI "http://192.168.4.1/"  ///< DHCP option 114 and redirect target
#define CONFIG_DNS_PORT 53                               ///< DNS UDP port
#define CONFIG_DNS_BUF_SIZE 512                          ///< Largest DNS packet handled
#define CONFIG_DNS_MAX_PER_POLL 4                        ///< Packets answered per poll
#define CONFIG_DNS_TTL_S 60                              ///< TTL of the A answer (seconds)
```

`sdkconfig.defaults` gets `CONFIG_LWIP_MAX_SOCKETS=16` (the HTTP server's
default 7 sockets plus its 3 internal ones already fill the default 10).

### D2. Reply builder — `firmware/xiao/include/captive_dns.h`, `src/captive_dns.cpp`

```cpp
size_t captive_dns_build_reply(const uint8_t* query, size_t qlen, uint32_t ip,
                               uint8_t* out, size_t out_len);  // reply length, or 0 for no reply
```

`ip` is in host order (`0xC0A80401` is 192.168.4.1). Steps:
1. `qlen < 12` or `qlen > CONFIG_DNS_BUF_SIZE` → 0.
2. Header: `query[2] & 0x80` (QR) must be 0 and `(query[2] >> 3) & 0x0F`
   (opcode) must be 0; QDCOUNT (`query[4..5]`, big-endian) must be 1; else 0.
   ANCOUNT, NSCOUNT and ARCOUNT are ignored.
3. Name, from offset 12: repeat { `n = query[off]`; if `n == 0`, `off++` and
   stop; if `n & 0xC0`, return 0; if `n > 63`, return 0; `off += 1 + n` }.
   If the name (length bytes, labels and the final 0) exceeds 255 bytes, or
   any read would pass `qlen`, return 0.
4. QTYPE and QCLASS: 4 more bytes must fit in `qlen` (else 0);
   `qend = off + 4`. `answer = (QTYPE == 1 && QCLASS == 1)`.
5. `size = qend + (answer ? 16 : 0)`; if `size > out_len`, return 0.
6. Write: `out[0..1] = query[0..1]` (ID); `out[2] = 0x84 | (query[2] & 0x01)`
   (QR, AA, RD copied); `out[3] = 0x00`; QDCOUNT 1; ANCOUNT `answer ? 1 : 0`;
   NSCOUNT 0; ARCOUNT 0; then `query[12 .. qend)` (the question).
7. If `answer`, append `C0 0C` (pointer to the name), `00 01`, `00 01`, TTL
   `CONFIG_DNS_TTL_S` as 4 bytes big-endian, `00 04`, then `ip` as 4 bytes
   big-endian.
8. Return `size`.

Append `+<captive_dns.cpp>` to `build_src_filter`.

### D3. Adapter API and fake — `firmware/xiao/include/captive_dns_idf.h`

```cpp
bool   captive_dns_idf_start(const char* portal_uri);  // DNS socket + DHCP option 114; false on error
size_t captive_dns_idf_recv(uint8_t* buf, size_t len, uint32_t* peer_ip, uint16_t* peer_port);  // 0 when none waiting; never waits
bool   captive_dns_idf_send(const uint8_t* buf, size_t len, uint32_t peer_ip, uint16_t peer_port);
```

Addresses and ports are in host order. Fake (`test/test_mock_net.cpp` /
`.h`, namespace `mock_net`): a FIFO of up to 8 injected packets of up to
`CONFIG_DNS_BUF_SIZE` bytes, each with its peer.

```cpp
void           set_dns_start_ok(bool ok);   // default true
uint16_t       dns_start_calls();
const char*    last_portal_uri();           // "" before the first start
bool           inject_dns_packet(const uint8_t* data, size_t len, uint32_t peer_ip, uint16_t peer_port);  // false when full
uint16_t       dns_send_calls();
const uint8_t* last_dns_sent(size_t* len);  // copy of the last packet sent
uint32_t       last_dns_peer_ip();          // 0 before the first send
uint16_t       last_dns_peer_port();        // 0
```

### D4. Service — `captive_dns.h` / `captive_dns.cpp` (continued)

```cpp
bool     captive_dns_init();
void     captive_dns_poll();
uint32_t captive_dns_reply_count();  // replies sent since init
```

File-static `bool g_started`, `uint32_t g_replies`, and two
`CONFIG_DNS_BUF_SIZE` static buffers (query, reply).

- `captive_dns_init()`: reset; if `!captive_dns_idf_start(CONFIG_CAPTIVE_PORTAL_URI)`,
  log `dns: captive portal failed` and return false; log
  `dns: captive portal on ` + `CONFIG_WIFI_AP_IP_STR`, `g_started = true`,
  return true.
- `captive_dns_poll()`: if `!g_started`, return. Up to
  `CONFIG_DNS_MAX_PER_POLL` times: `n = captive_dns_idf_recv(…)`; stop when
  `n == 0`; `r = captive_dns_build_reply(query, n, CONFIG_WIFI_AP_IP_U32, reply, sizeof(reply))`;
  if `r > 0` and `captive_dns_idf_send(reply, r, peer_ip, peer_port)`,
  `g_replies++`. Nothing is logged per packet.

### D5. Adapter — `firmware/xiao/src/captive_dns_idf.cpp`

Whole body inside `#ifdef ESP_PLATFORM`. Includes `"captive_dns_idf.h"`,
`"config.h"`, `<string.h>`, `<fcntl.h>`, `"esp_netif.h"`, `"lwip/sockets.h"`.
File-static `int s_sock = -1`.

- `captive_dns_idf_start(uri)`:
  1. `esp_netif_t* ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF")`
     (false if `nullptr`); `esp_netif_dhcps_stop(ap)` (its result is ignored:
     the server may already be stopped);
     `esp_netif_dhcps_option(ap, ESP_NETIF_OP_SET, ESP_NETIF_CAPTIVEPORTAL_URI, (void*)uri, strlen(uri))`
     must return `ESP_OK`; `esp_netif_dhcps_start(ap)`.
  2. `s_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)`; bind to
     `INADDR_ANY`, port `CONFIG_DNS_PORT`; `fcntl(s_sock, F_SETFL, O_NONBLOCK)`.
     False on any failure (close the socket first).
- `captive_dns_idf_recv`: `recvfrom(s_sock, buf, len, MSG_DONTWAIT, …)`;
  return 0 when it returns ≤ 0; peer address and port with `ntohl`/`ntohs`.
- `captive_dns_idf_send`: `sendto` to the peer (`htonl`/`htons`); true when
  it sent `len` bytes.

### D6. Redirect — `firmware/xiao/src/web_server_idf.cpp`

After the URI handlers are registered in `web_server_idf_start`:
`httpd_register_err_handler(s_server, HTTPD_404_NOT_FOUND, redirect_404)`
(false if it fails). `static esp_err_t redirect_404(httpd_req_t* req, httpd_err_code_t)`:
`httpd_resp_set_status(req, "303 See Other")`,
`httpd_resp_set_hdr(req, "Location", CONFIG_CAPTIVE_PORTAL_URI)`,
`httpd_resp_send(req, "Redirect to the rover", HTTPD_RESP_USE_STRLEN)`,
return `ESP_OK`. (iOS only detects a portal when the redirect has a body.)

### D7. App wiring — `firmware/xiao/src/app.cpp`

After the `web_server` block in `app_init()`: `captive_dns_init()`, then
`captive_dns: ` + `OK`/`FAIL`, counting a failure. `app_loop_once()` becomes
`wifi_mgr_poll(); web_server_poll(); link_mgr_poll(); captive_dns_poll();`.
`test_app_init_logs_in_order` expects exactly:

```
"XIAO firmware starting\n"
"wifi: AP obsidian-A1B2 channel 6\n"
"wifi_mgr: OK\n"
"link_mgr: OK\n"
"web: http server on port 80\n"
"web_server: OK\n"
"dns: captive portal on 192.168.4.1\n"
"captive_dns: OK\n"
"XIAO firmware initialized \xE2\x80\x94 all subsystems ready\n"
```

### D8. Tests (Unity, env `test_xiao_esp32s3`)

Every test is registered with `RUN_TEST` in `test/test_main.cpp`.
`test_captive_dns.cpp` has a file-static helper
`static size_t make_query(uint16_t id, uint8_t flags_hi, const char* name, uint16_t qtype, uint8_t* out)`:
it writes a 12-byte header (ID, `flags_hi` then `0x00`, QDCOUNT 1, other
counts 0), the name as labels split on `.` ending with 0, QTYPE, and QCLASS 1,
and returns the length. Queries below use `flags_hi = 0x01` (RD) unless
stated.

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test/test_captive_dns.cpp` | `test_captive_dns_a_query_answered`, `test_captive_dns_rd_copied`, `test_captive_dns_aaaa_no_answer`, `test_captive_dns_edns_dropped`, `test_captive_dns_rejects_short`, `test_captive_dns_rejects_response`, `test_captive_dns_rejects_two_questions`, `test_captive_dns_rejects_pointer`, `test_captive_dns_rejects_truncated`, `test_captive_dns_out_buffer_small` |
| 1.2 | `test/test_net_mock.cpp` | `test_net_mock_dns_defaults` |
| 1.3 | `test/test_captive_dns.cpp` | `test_captive_dns_init_starts`, `test_captive_dns_init_fail`, `test_captive_dns_poll_replies_to_sender`, `test_captive_dns_poll_drops_bad`, `test_captive_dns_poll_four_per_poll`, `test_captive_dns_poll_before_init_idle` |

Notes:
- `test_captive_dns_a_query_answered`: `make_query(0x1234, 0x01, "connectivitycheck.gstatic.com", 1, q)`
  (47 bytes: 12 + 31 name + 4), reply into 512 bytes with `0xC0A80401` →
  length 63; bytes 0–11 are `12 34 85 00 00 01 00 01 00 00 00 00`; bytes
  12–46 equal the query's; bytes 47–62 are
  `C0 0C 00 01 00 01 00 00 00 3C 00 04 C0 A8 04 01`.
- `test_captive_dns_rd_copied`: `flags_hi = 0x00` → reply byte 2 is `0x84`.
- `test_captive_dns_aaaa_no_answer`: QTYPE 28 → length equals the query
  length, ANCOUNT (bytes 6–7) is 0.
- `test_captive_dns_edns_dropped`: an `A` query with ARCOUNT 1 and the 11-byte
  OPT record `00 00 29 10 00 00 00 00 00 00 00` appended → length is the
  query length without the OPT record plus 16; ARCOUNT (bytes 10–11) is 0.
- `test_captive_dns_rejects_short`: 11 bytes → 0.
- `test_captive_dns_rejects_response`: `flags_hi = 0x81` → 0.
- `test_captive_dns_rejects_two_questions`: QDCOUNT set to 2 → 0.
- `test_captive_dns_rejects_pointer`: name bytes replaced by `C0 0C` → 0.
- `test_captive_dns_rejects_truncated`: a valid query cut 2 bytes short → 0.
- `test_captive_dns_out_buffer_small`: the `A` query with a 62-byte output → 0.
- `test_net_mock_dns_defaults`: `captive_dns_idf_start("u")` true,
  `last_portal_uri() == "u"`; `captive_dns_idf_recv` returns 0 when nothing is
  injected; an injected 3-byte packet comes back with its peer;
  `captive_dns_idf_send` records `dns_send_calls() == 1` and the peer.
- `test_captive_dns_init_starts`: true, `last_portal_uri() == "http://192.168.4.1/"`,
  log exactly `"dns: captive portal on 192.168.4.1\n"`.
- `test_captive_dns_init_fail`: `set_dns_start_ok(false)` → false, log exactly
  `"dns: captive portal failed\n"`.
- `test_captive_dns_poll_replies_to_sender`: init; inject the `A` query from
  `0xC0A80402`, port 5353; poll → `dns_send_calls() == 1`, peer
  `0xC0A80402`/5353, the sent bytes equal the `a_query_answered` reply,
  `captive_dns_reply_count() == 1`.
- `test_captive_dns_poll_drops_bad`: init; inject 5 bytes; poll → 0 sends.
- `test_captive_dns_poll_four_per_poll`: init; inject six `A` queries; poll →
  4 sends; poll → 6 sends in total.
- `test_captive_dns_poll_before_init_idle`: `set_dns_start_ok(false)`,
  `captive_dns_init()` (false); inject a query; poll → 0 sends. (A failed
  init leaves `g_started` false whatever earlier tests did.)

## Risks / Trade-offs

- [Phones may show "no internet" and keep other traffic on mobile data] →
  expected; traffic to 192.168.4.1 stays on Wi-Fi.
- [The sign-in sheet is a limited browser that can close when the user
  switches apps] → roadmap 005's page tells the user to open it in a full
  browser.
- [`CONFIG_DNS_TTL_S` 60 s caches the answer briefly] → harmless: every name
  maps to the rover anyway.

## Open Questions

None.
