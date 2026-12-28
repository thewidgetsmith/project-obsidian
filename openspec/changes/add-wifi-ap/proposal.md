# Proposal

## Why

The phone controls the rover by joining a Wi-Fi network the rover itself
provides; there is no other network and no internet. The XIAO foundation left
`wifi_mgr` as a stub. This change makes the XIAO start a WPA2 access point
that a phone can join, so the web server changes that follow have a network
to serve on. Part 1 of 5 of the XIAO Wi-Fi web server (roadmap 004).

## What Changes

- Replace the `wifi_mgr` stub with a real module: it reads the soft-AP MAC,
  names the network `obsidian-XXXX` (last two MAC bytes in hex), starts a
  WPA2 access point on a fixed channel with Wi-Fi power save off, and logs
  when the number of joined phones changes.
- Put the ESP-IDF calls in a thin adapter, `src/wifi_mgr_idf.cpp`, behind a
  host-safe header `include/wifi_mgr_idf.h`. Host tests replace the adapter
  with a network mock, `test/test_mock_net.cpp`, which later changes extend.
- Add the AP settings to `config.h`. The password is committed on purpose:
  the rover is a toy on its own network with no internet access (user
  decision; a stronger scheme would be its own change).
- Update the XIAO layout page with the adapter-header and network-mock rules.
- Make the `xiao-runtime` boot requirement match the code (`link_mgr`
  replaced `uart_if`) and drop the stub requirement, which no longer applies.

## Capabilities

### New Capabilities

- `xiao-wifi-ap`: the rover's access point, its name, settings and station
  logging.

### Modified Capabilities

- `xiao-runtime`: "Boot sequence" (which still named the `uart_if` stub) is
  replaced by "Module boot sequence", stated for any list of modules;
  "Module stubs" is removed because no stub remains.

## Impact

- New: `firmware/xiao/include/wifi_mgr_idf.h`, `firmware/xiao/src/wifi_mgr_idf.cpp`,
  `firmware/xiao/test/test_mock_net.h`, `firmware/xiao/test/test_mock_net.cpp`,
  `firmware/xiao/test/test_net_mock.cpp`, `firmware/xiao/test/test_wifi_mgr.cpp`.
- Changed: `firmware/xiao/include/config.h`, `firmware/xiao/include/wifi_mgr.h`,
  `firmware/xiao/src/wifi_mgr.cpp`, `firmware/xiao/test/test_main.cpp`,
  `firmware/xiao/test/test_app.cpp`, `docs/reference/layout-xiao.md`.
- Deleted: `firmware/xiao/test/test_stubs.cpp`.
- No new third-party dependencies (Wi-Fi, NVS and netif are part of ESP-IDF).
- Out of scope, and the change that picks it up:
  - HTTP server, `/` page and `/status`: `add-web-server`.
  - WebSocket control: `add-web-control`.
  - Captive-portal DNS and DHCP option 114: `add-captive-portal`.
  - `obsidian.local`: `add-mdns`.
  - Joining another network (station mode): not planned.
- HIL (user): the phone sees `obsidian-XXXX`, joins with the password and gets
  a 192.168.4.x address; the XIAO log shows the AP line at boot and a
  `wifi: stations 1` line when the phone joins and `wifi: stations 0` when it
  leaves; the link to the ATmega stays up meanwhile.
