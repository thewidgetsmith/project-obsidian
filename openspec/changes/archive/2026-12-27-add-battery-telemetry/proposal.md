# Proposal

## Why

The XIAO needs battery voltage, current and the motor controller's status
for the HUD and for safety decisions. The ATmega foundation left `telemetry`
as a stub. With the link up in both directions, this change replaces it with
real sampling and a 10 Hz `TELEMETRY` stream. Part 4 of 4 of the UART link
(roadmap 003); after it, roadmap 003 is done.

## What Changes

- Add `motor_outputs_enabled()` to `motor`, for the MOTORS_ENABLED flag.
- Replace the ATmega `telemetry` stub: integer conversion of the averaged
  ADC readings to millivolts and milliamps, status flags, and 8-sample
  averaging with one `TELEMETRY` frame every 100 ms.

## Capabilities

### New Capabilities

- `battery-telemetry`: battery sampling, conversion, status flags and the
  10 Hz telemetry stream.

### Modified Capabilities

None. (Depends on `add-atmega-command-handler` for the transport and
`cmd_handler_is_timed_out()`, and on `add-xiao-link-manager` for its HIL
checks, both archived first. `telemetry_init()` / `telemetry_poll()` keep the
foundation's signatures, so `app.cpp` does not change.)

## Impact

- New: `firmware/atmega/test/test_telemetry.cpp`.
- Changed: `firmware/atmega/include/motor.h`, `firmware/atmega/src/motor.cpp`,
  `firmware/atmega/include/telemetry.h`, `firmware/atmega/src/telemetry.cpp`,
  `firmware/atmega/include/config.h`, `firmware/atmega/test/test_motor.cpp`,
  `firmware/atmega/test/test_main.cpp`.
- No new third-party dependencies.
- Out of scope, and the change that picks it up:
  - Showing battery data on the HUD: roadmap 009.
  - Acting on low battery or overcurrent (for example limiting drive): a
    later safety change, not yet on the roadmap.
  - Calibrating the conversion constants: done during this change's HIL
    check; only `config.h` values change.
- HIL (user): `telemetry 10 …` lines once a second on the XIAO console;
  voltage within ±5 % of a multimeter at the pack after calibration;
  MOTORS_ENABLED set and LINK_TIMEOUT clear while the link is up.
