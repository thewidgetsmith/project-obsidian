# Proposal

## Why

Joystick-driven drive commands must reach the motor controller at 100 Hz,
the link must come up on its own whatever the power-up order, and the XIAO
must notice when the ATmega goes quiet. The XIAO foundation left `uart_if` as
a stub for this. With `add-atmega-command-handler` answering on the other
end, this change brings the link up end to end. Part 3 of 4 of the UART link
(roadmap 003).

## What Changes

- Replace the XIAO `uart_if` stub with a framed transport over the HAL UART
  (the same API as the ATmega's): non-blocking receive with a 10 ms
  inter-byte timeout, frame send.
- Add `link_mgr`: HELLO handshake with 1 s retry, `DRIVE` every 10 ms,
  500 ms uplink watchdog, version-mismatch handling, battery storage with
  staleness, a once-a-second telemetry log line, and a small control/battery
  API for later XIAO features.
- Wire `link_mgr` into `app.cpp` in place of `uart_if`.

## Capabilities

### New Capabilities

- `xiao-link-manager`: link establishment, control tick, uplink watchdog and
  the control/battery API for later XIAO features.

### Modified Capabilities

None. (Depends on `add-uart-protocol` and, for its HIL checks,
`add-atmega-command-handler` being archived. The foundation's `uart_if` stub
is replaced without changing `app_init`'s contract.)

## Impact

- New: `firmware/xiao/include/link_mgr.h`, `firmware/xiao/src/link_mgr.cpp`,
  `firmware/xiao/test/test_uart_if.cpp`, `firmware/xiao/test/test_link_mgr.cpp`.
- Changed: `firmware/xiao/include/uart_if.h`, `firmware/xiao/src/uart_if.cpp`,
  `firmware/xiao/include/config.h`, `firmware/xiao/platformio.ini`,
  `firmware/xiao/src/app.cpp`, `firmware/xiao/test/test_app.cpp`,
  `firmware/xiao/test/test_stubs.cpp`, `firmware/xiao/test/test_main.cpp`.
- No new third-party dependencies.
- Out of scope, and the change that picks it up:
  - Battery sampling and `TELEMETRY` on the ATmega: `add-battery-telemetry`
    (this change already stores `TELEMETRY` when it arrives).
  - Setting the drive from the web UI joysticks: roadmap 007/008.
  - Showing battery data on the HUD: roadmap 009.
- HIL (user): handshake and link up within 1 s in either power-up order;
  `DRIVE` at ~100 Hz with ACKs; link down within ~500 ms of unplugging and up
  within 1 s of replugging; either board power-cycled without resetting the
  other; holding the XIAO in reset makes the ATmega log `motion timeout`
  (the `atmega-command-handler` "HIL: XIAO held in reset" scenario). These
  also cover the `uart-protocol` "HIL: Link wiring" scenario.
