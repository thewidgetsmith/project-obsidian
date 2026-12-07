# Proposal

## Why

The motor controller must accept drive commands from the XIAO, answer each
one, and stop the motors on its own if commands stop arriving. The ATmega
foundation left `uart_if` as a stub for this. This change makes the ATmega
side of the link work on its own, testable with injected frames, before the
XIAO side exists. Part 2 of 4 of the UART link (roadmap 003).

## What Changes

- Replace the ATmega `uart_if` stub with a framed transport over the HAL
  UART: non-blocking receive with a 10 ms inter-byte timeout, frame send.
- Add `cmd_handler`: validate and store `DRIVE`, handle `STOP` and `HELLO`,
  send one reply per valid frame, and zero the drive and stop the motors when
  no valid `DRIVE`/`STOP` has arrived for 100 ms.
- Rate-limited command logging, and a `motion timeout` line, on the debug log port.
- Wire `cmd_handler` into `app.cpp` in place of `uart_if`.

## Capabilities

### New Capabilities

- `atmega-command-handler`: command validation, replies, the motion-timeout
  failsafe, gimbal angle mapping and rate-limited logging on the motor
  controller.

### Modified Capabilities

None. (Depends on `add-uart-protocol` being archived. The foundation's
`uart_if` stub is replaced without changing `app_init`'s contract.)

## Impact

- New: `firmware/atmega/include/cmd_handler.h`, `firmware/atmega/src/cmd_handler.cpp`,
  `firmware/atmega/test/test_uart_if.cpp`, `firmware/atmega/test/test_cmd_handler.cpp`.
- Changed: `firmware/atmega/include/uart_if.h`, `firmware/atmega/src/uart_if.cpp`,
  `firmware/atmega/include/config.h`, `firmware/atmega/platformio.ini`,
  `firmware/atmega/src/app.cpp`, `firmware/atmega/test/test_app.cpp`,
  `firmware/atmega/test/test_stubs.cpp`, `firmware/atmega/test/test_main.cpp`.
- No new third-party dependencies.
- Out of scope, and the change that picks it up:
  - Driving the motors from `DRIVE` (reads `cmd_handler_get_drive`): the
    kinematics change (roadmap 010).
  - Servo output from the gimbal angle: roadmap 012.
  - Battery sampling and `TELEMETRY` frames: `add-battery-telemetry`.
  - The XIAO side of the link: `add-xiao-link-manager`.
- HIL (user): boots with `cmd_handler: OK` on the debug log port and the
  motors stay stopped with nothing on the link. The spec's "HIL: XIAO held in
  reset" scenario needs the XIAO link manager, so it is checked in
  `add-xiao-link-manager`.
