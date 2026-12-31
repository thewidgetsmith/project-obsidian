# Changelog

All notable changes to Project Obsidian are documented here.

## [Unreleased]

### Added

- Captive portal (`add-captive-portal`): a phone that joins `obsidian-XXXX`
  is sent to the rover's page on its own. A polled DNS responder
  (`firmware/xiao/include/captive_dns.h`, `firmware/xiao/src/captive_dns.cpp`)
  listens on UDP port 53 and answers every `A` query with 192.168.4.1
  (TTL `CONFIG_DNS_TTL_S`, 60 s); every other query type gets no answer
  records and malformed packets get no reply. The ESP-IDF side — the DNS
  socket and DHCP option 114 advertising `http://192.168.4.1/` — sits in a
  thin adapter (`firmware/xiao/include/captive_dns_idf.h`,
  `firmware/xiao/src/captive_dns_idf.cpp`) that host tests fake via the
  network mock. The HTTP server now answers unknown paths (the phones'
  connectivity probes such as `/generate_204`) with `303 See Other` to
  `http://192.168.4.1/` and a short body, which iOS needs
  (`firmware/xiao/src/web_server_idf.cpp`). `CONFIG_LWIP_MAX_SOCKETS` is
  raised to 16 in `firmware/xiao/sdkconfig.defaults` so the DNS socket fits
  next to the HTTP server's sockets. `app.cpp` calls `captive_dns_init()`
  after `web_server` (log lines `dns: captive portal on 192.168.4.1` and
  `captive_dns: OK/FAIL`) and `captive_dns_poll()` last in the main loop.
  New config constants `CONFIG_WIFI_AP_IP_U32` / `CONFIG_WIFI_AP_IP_STR` /
  `CONFIG_CAPTIVE_PORTAL_URI` / `CONFIG_DNS_PORT` / `CONFIG_DNS_BUF_SIZE` /
  `CONFIG_DNS_MAX_PER_POLL` / `CONFIG_DNS_TTL_S` in
  `firmware/xiao/include/config.h`. Part 4 of 5 of the XIAO Wi-Fi web server
  (roadmap 004); the sign-in sheet on an Android phone and an iPhone,
  `nslookup example.com 192.168.4.1` and
  `curl -i http://192.168.4.1/generate_204` are hardware-in-the-loop checked.

- 17 new Unity host unit tests (`firmware/xiao/test/test_captive_dns.cpp`,
  plus a network-mock DNS test).

- WebSocket control channel (`add-web-control`): adds a WebSocket on the
  XIAO's HTTP server at `/ws`
  (`firmware/xiao/include/web_server_idf.h`,
  `firmware/xiao/src/web_server_idf.cpp`), enabled by
  `CONFIG_HTTPD_WS_SUPPORT=y` in `firmware/xiao/sdkconfig.defaults`. One-line
  text commands per frame — `D <thrust> <strafe> <yaw> <gimbal>` with values
  in ±1000, `S` to stop — are parsed by a verb table in the new `web_cmd`
  module (`firmware/xiao/include/web_cmd.h`, `firmware/xiao/src/web_cmd.cpp`);
  unknown verbs are ignored and counted, never errors. One controlling client
  at a time: the first WebSocket to connect holds the controller slot, any
  other is closed with code 4001 `controller busy` (new `web_ctl` module,
  `firmware/xiao/include/web_ctl.h`, `firmware/xiao/src/web_ctl.cpp`).
  Control-loss stop: `STOP` is sent to the ATmega after
  `CONFIG_WEB_CONTROL_TIMEOUT_MS` (300 ms) without a valid command or when the
  controller's socket closes; drive commands while the link is down set a zero
  drive. `web_server_poll()` runs the control logic and pushes the status JSON
  with `"ctl":true` to the controller every `CONFIG_WEB_STATUS_PUSH_MS`
  (500 ms). New config constants `CONFIG_WEB_CMD_MAX_LEN` /
  `CONFIG_WEB_CMD_VERB_MAX` / `CONFIG_WEB_CMD_MAX_ARGS` / `CONFIG_WEB_WS_RX_MAX`
  / `CONFIG_WEB_CONTROL_TIMEOUT_MS` / `CONFIG_WEB_STATUS_PUSH_MS` /
  `CONFIG_WEB_WS_CLOSE_BUSY` in `firmware/xiao/include/config.h`. Part 3 of 5
  of the XIAO Wi-Fi web server (roadmap 004); driving from a laptop with
  `websocat ws://192.168.4.1/ws` on the AP is hardware-in-the-loop checked.

- 23 new Unity host unit tests (`firmware/xiao/test/test_web_cmd.cpp`,
  `firmware/xiao/test/test_web_ctl.cpp`, plus the network-mock and web-server
  push tests).

- XIAO web server (`add-web-server`): adds an HTTP server on port 80
  (`firmware/xiao/include/web_server.h`, `firmware/xiao/src/web_server.cpp`)
  with two routes — `GET /` serves the embedded status page
  (`firmware/xiao/web/index.html`, embedded through `EMBED_TXTFILES` in
  `firmware/xiao/src/CMakeLists.txt`), and `GET /status` returns the rover
  state as JSON (`application/json`, `Cache-Control: no-store`) from the
  `web_status` formatter (`firmware/xiao/include/web_status.h`,
  `firmware/xiao/src/web_status.cpp`): link state, battery voltage/current and
  flags over the UART link, the API version and a `ctl` flag that stays false
  until the control change. The ESP-IDF calls sit in a thin adapter behind a
  host-safe header (`firmware/xiao/src/web_server_idf.cpp`,
  `firmware/xiao/include/web_server_idf.h`) that host tests fake via the
  network mock (`firmware/xiao/test/test_mock_net.cpp`). The module publishes a
  status snapshot every `CONFIG_WEB_SNAPSHOT_MS` (100 ms) and never blocks;
  `app.cpp` logs `web: http server on port 80` and `web_server: OK/FAIL` at
  boot and calls `web_server_poll()` from the main loop. New config constants
  `CONFIG_WEB_API_VERSION` / `CONFIG_WEB_STATUS_BUF_SIZE` /
  `CONFIG_WEB_HTTP_PORT` / `CONFIG_WEB_SNAPSHOT_MS` in
  `firmware/xiao/include/config.h`. Part 2 of 5 of the XIAO Wi-Fi web server
  (roadmap 004); the page and the JSON are hardware-in-the-loop checked.

- Link-state tracking (`add-web-server`): `link_mgr` now records why the link
  is down — `link_reason_t` (`LINK_REASON_NONE`, `LINK_REASON_NO_REPLY`,
  `LINK_REASON_VERSION_MISMATCH`), whether any uplink frame arrived since
  boot, the age of the last uplink frame and the peer's protocol version — and
  exposes it through `link_mgr_get_state()`
  (`firmware/xiao/include/link_mgr.h`, `firmware/xiao/src/link_mgr.cpp`). The
  status JSON turns that into `err` / `err_detail` fields, e.g.
  `"motor controller silent for 1234 ms"` or
  `"motor controller protocol v2, XIAO v1"`.

- HAL critical sections (`add-web-server`): `hal::critical_enter()` /
  `hal::critical_exit()`
  (`firmware/xiao/include/hal/hal.h`, `firmware/xiao/src/hal/hal.cpp`) are
  reentrant critical sections over a `portMUX_TYPE` that disable scheduling, so
  the web server can copy the shared status snapshot atomically from the main
  loop and from the HTTP task. The mock tracks the depth and the enter count.

- 15 Unity host unit tests (`firmware/xiao/test/test_web_status.cpp`,
  `firmware/xiao/test/test_web_server.cpp`, plus link-state, critical-section
  and network-mock tests); 86/86 XIAO tests passing.

- PlatformIO embed build fix (`add-web-server`): `firmware/xiao/scripts/embed_index.py`
  (run as `extra_scripts = post:` in `[env:xiao_esp32s3]` only) generates
  `$BUILD_DIR/index.html.S` with ESP-IDF's `data_file_embed_asm.cmake`, because
  PlatformIO's SCons layer compiles the project component's generated `.S` but
  never generates it for the project target.

- XIAO Wi-Fi access point (`add-wifi-ap`): replaces the `wifi_mgr` stub with a
  WPA2 soft-AP named `obsidian-XXXX` — the last two bytes of the soft-AP MAC
  in uppercase hex — on channel 6, at most 4 stations, power save off
  (`firmware/xiao/src/wifi_mgr.cpp`, `firmware/xiao/include/config.h`); ESP-IDF
  calls sit in a thin adapter behind a host-safe header
  (`firmware/xiao/src/wifi_mgr_idf.cpp`, `firmware/xiao/include/wifi_mgr_idf.h`)
  that host tests fake via the network mock
  (`firmware/xiao/test/test_mock_net.cpp`). Logs `wifi: AP <ssid> channel <n>`
  at boot and `wifi: stations <n>` on join/leave (polled at most 1 Hz). New
  Unity host tests in `firmware/xiao/test/test_wifi_mgr.cpp` and
  `firmware/xiao/test/test_net_mock.cpp`; the `test_stubs.cpp` stub test is
  deleted. Part 1 of 5 of the XIAO Wi-Fi web server (roadmap 004); phone join
  is hardware-in-the-loop checked.

- ATmega battery telemetry (`add-battery-telemetry`): replaces the
  `telemetry` stub with real sampling
  (`firmware/atmega/include/telemetry.h`, `firmware/atmega/src/telemetry.cpp`)
  — every `CONFIG_TELEMETRY_PERIOD_MS` (100 ms) it takes an 8-sample average
  of the battery voltage and current ADC channels, converts them to
  millivolts and milliamps with pure 32-bit integer math, computes the status
  flags (MOTORS_ENABLED, LINK_TIMEOUT, OVER/UNDERVOLTAGE, OVERCURRENT) and
  sends one `TELEMETRY` frame over the link (10 Hz). Adds
  `motor_outputs_enabled()` to the motor module for the MOTORS_ENABLED flag
  (`firmware/atmega/include/motor.h`, `firmware/atmega/src/motor.cpp`). New
  config constants `CONFIG_TELEMETRY_PERIOD_MS` / `CONFIG_ADC_REF_MV` /
  `CONFIG_BATT_*` in `firmware/atmega/include/config.h`; the divider and
  current-sensor values (`CONFIG_BATT_VDIV_RATIO_X1000`,
  `CONFIG_BATT_CURRENT_MV_PER_A`) were verified against a multimeter during
  HIL testing and needed no calibration adjustment.
  Part 4 of 4 of the UART link (roadmap 003); link wiring is
  hardware-in-the-loop checked.
- 11 new Unity host unit tests (`firmware/atmega/test/test_telemetry.cpp`,
  plus one motor test); 75/75 ATmega tests passing.
- XIAO link manager (`add-xiao-link-manager`): replaces the `uart_if` stub
  with a framed UART transport over the HAL UART
  (`firmware/xiao/include/uart_if.h`, `firmware/xiao/src/uart_if.cpp`) —
  non-blocking receive with a 10 ms inter-byte timeout, frame send, and an
  error counter saturating at 0xFFFF — and adds `link_mgr`
  (`firmware/xiao/include/link_mgr.h`, `firmware/xiao/src/link_mgr.cpp`),
  which brings the link up on its own: HELLO handshake with 1 s retry,
  DRIVE every 10 ms (clamped ±1000), STOP, a 500 ms uplink watchdog with
  `link up` / `link down` / `link version mismatch` transition logs,
  battery storage from TELEMETRY with staleness, and a once-a-second
  telemetry log line (`telemetry <count> <voltage_mv> <current_ma> <flags>`),
  plus a small control/battery API (`link_mgr_set_drive`,
  `link_mgr_send_stop`, `link_mgr_is_up`, `link_mgr_get_battery`). Wired
  into `app.cpp` (`link_mgr: OK/FAIL` startup line; `app_loop_once()` =
  `wifi_mgr_poll(); link_mgr_poll();`). New config constants
  `CONFIG_LINK_CONTROL_TICK_MS` / `CONFIG_LINK_HELLO_RETRY_MS` /
  `CONFIG_LINK_WATCHDOG_MS` / `CONFIG_LINK_TELEMETRY_LOG_MS` in
  `firmware/xiao/include/config.h`. Part 3 of 4 of the UART link
  (roadmap 003); link wiring is hardware-in-the-loop checked.
- 21 Unity host unit tests (`firmware/xiao/test/test_uart_if.cpp`,
  `firmware/xiao/test/test_link_mgr.cpp`); 59/59 XIAO tests passing.
- ATmega command handler (`add-atmega-command-handler`): replaces the
  `uart_if` stub with a framed UART transport
  (`firmware/atmega/include/uart_if.h`, `firmware/atmega/src/uart_if.cpp`) —
  non-blocking receive with a 10 ms inter-byte timeout, frame send, and an
  error counter — and adds `cmd_handler`
  (`firmware/atmega/include/cmd_handler.h`, `firmware/atmega/src/cmd_handler.cpp`),
  which validates DRIVE/STOP/HELLO frames from the XIAO, sends one reply per
  frame, zeroes the drive and stops the motors 100 ms after the last valid
  command (motion-timeout failsafe), rate-limits command/ACK logging on the
  debug log port, and maps the gimbal angle. Wired into `app.cpp`
  (`cmd_handler: OK` startup line; `app_loop_once()` =
  `cmd_handler_poll(); telemetry_poll();`). New config constants
  `CONFIG_MOTION_TIMEOUT_MS` / `CONFIG_CMD_LOG_INTERVAL_MS` in
  `firmware/atmega/include/config.h`.
- 17 Unity host unit tests (`firmware/atmega/test/test_uart_if.cpp`,
  `firmware/atmega/test/test_cmd_handler.cpp`); 64/64 ATmega tests passing.
- Shared UART wire protocol (`firmware/shared/protocol.h`): the single,
  header-only, C-compatible definition of the link between the XIAO
  ESP32-S3 and the ATmega328P — frame format START(0x7E)/LEN/CMD/PAYLOAD/
  CRC-8/END, CRC-8 (poly 0x07, init 0x00), command IDs (HELLO, DRIVE, STOP
  downlink; TELEMETRY, HELLO_ACK, ACK uplink), status codes, telemetry
  flags, little-endian payload encoders for DRIVE and TELEMETRY, and a
  byte-wise parser with a fixed staging buffer that recovers from line
  noise (bad CRC, wrong END, over-long LEN, inter-byte timeout; resync on
  the next START byte). No module uses it yet.
- 15 protocol host unit tests per board (`firmware/{xiao,atmega}/test/
  test_protocol.cpp`, identical on both), plus `test_protocol_c.c` proving
  the header compiles as C. Link wiring is hardware-in-the-loop checked
  by `add-xiao-link-manager` and `add-battery-telemetry`.
- ATmega328P firmware foundation (`firmware/atmega/`): build skeleton
  (PlatformIO + Arduino, host test env), `config.h`, the `obsidian::hal`
  HAL interface with its Arduino implementation and a host test mock,
  `obsidian::utils` helpers (flash-string logging, bit ops, clamp,
  formatting), a `motor` module with safe-state init and stop through the
  74HC595, `telemetry` and `uart_if` stubs, and the app boot sequence
  (`app_init` / `app_loop_once`, safe motor outputs first) wired into
  `main.cpp`.
- 33 Unity host unit tests covering the HAL mock, utils, motor safe state,
  module stubs and the app boot sequence.

The UART protocol change unblocks the follow-up changes
`add-atmega-command-handler`, `add-xiao-link-manager` and
`add-battery-telemetry`; `add-battery-telemetry` completes spec 003, part 4
of 4. The XIAO foundation unblocks `add-web-server` and
`add-xiao-link-manager`.