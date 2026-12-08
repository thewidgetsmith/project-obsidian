# Changelog

All notable changes to Project Obsidian are documented here.

## [Unreleased]

### Added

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
  later by `add-xiao-link-manager`.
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
`add-battery-telemetry`. The XIAO foundation unblocks `add-wifi-server` and
`add-xiao-link-manager`.