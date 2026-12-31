# Proposal

## Why

When a phone joins `obsidian-XXXX` it should open the rover's page by itself
instead of the operator typing `http://192.168.4.1/`. Phones look for a
"captive portal" (the hotel Wi-Fi sign-in sheet) right after joining; this
change makes the rover answer as one. Part 4 of 5 of the XIAO Wi-Fi web
server (roadmap 004).

## What Changes

- Add `captive_dns`: a minimal DNS responder of our own, polled from the main
  loop on a non-blocking UDP socket (port 53), answering every `A` query with
  the AP's address and every other query with no answer. The packet parsing
  and building is pure and host-tested; malformed packets get no reply.
- Advertise the portal with DHCP option 114 (`http://192.168.4.1/`).
- Answer unknown HTTP paths (including the phones' connectivity probes such as
  `/generate_204` and `/hotspot-detect.html`) with `303 See Other` to
  `http://192.168.4.1/`, with a short body, which iOS needs.
- Raise `CONFIG_LWIP_MAX_SOCKETS` to 16 so the DNS socket fits next to the
  HTTP server's sockets.
- Initialize `captive_dns` at boot after `web_server` and poll it last in the
  main loop.

## Capabilities

### New Capabilities

- `xiao-captive-portal`: DNS replies, the DNS responder service, DHCP option
  114 and the HTTP redirect.

### Modified Capabilities

None. (`xiao-web-server` never specified unknown paths; they now redirect.)

## Impact

- New: `firmware/xiao/include/captive_dns.h`, `firmware/xiao/src/captive_dns.cpp`,
  `firmware/xiao/include/captive_dns_idf.h`, `firmware/xiao/src/captive_dns_idf.cpp`,
  `firmware/xiao/test/test_captive_dns.cpp`.
- Changed: `firmware/xiao/include/config.h`, `firmware/xiao/src/web_server_idf.cpp`,
  `firmware/xiao/src/app.cpp`, `firmware/xiao/test/test_app.cpp`,
  `firmware/xiao/test/test_mock_net.h`, `firmware/xiao/test/test_mock_net.cpp`, `firmware/xiao/test/test_net_mock.cpp`,
  `firmware/xiao/test/test_main.cpp`, `firmware/xiao/platformio.ini`,
  `firmware/xiao/sdkconfig.defaults`.
- No new third-party dependencies (lwIP sockets and the DHCP server are part
  of ESP-IDF; the example's DNS server is not reused).
- Out of scope, and the change that picks it up:
  - `obsidian.local` through mDNS: `add-mdns`.
  - Telling the user to leave the sign-in sheet for a full browser: the web
    UI, roadmap 005.
- HIL (user): an Android phone and an iPhone each pop up the sign-in sheet
  showing the placeholder page within a few seconds of joining; on a laptop
  joined to the AP, `nslookup example.com 192.168.4.1` answers 192.168.4.1
  and `curl -i http://192.168.4.1/generate_204` returns `303` with
  `Location: http://192.168.4.1/`; the link and the WebSocket control keep
  working while phones probe.
