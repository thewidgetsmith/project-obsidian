# Changelog

All notable changes to Project Obsidian are documented here.

## [Unreleased]

### Added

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
of 4. The XIAO foundation unblocks `add-wifi-server` and
`add-xiao-link-manager`.