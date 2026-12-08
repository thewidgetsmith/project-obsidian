# atmega-runtime Specification

## Purpose

The ATmega firmware skeleton: a clean build inside the flash and SRAM budget,
a boot sequence that puts the motor outputs in a safe state before anything
else, a non-blocking main loop, and the shared utility functions.

## Requirements

### Requirement: Clean build within budget

The `atmega328p` build SHALL produce `.pio/build/atmega328p/firmware.hex`
with no warnings in project sources, flash use ≤ 28672 bytes and SRAM use
≤ 1536 bytes, and `tools/run-checks.sh atmega` SHALL print `VERIFY PASS`.

#### Scenario: Verify the board

- **WHEN** `tools/run-checks.sh atmega --all-files` runs on the finished tree
- **THEN** the format, rules, lint, build and test steps all print `PASS` and the build line shows use within the budget

### Requirement: Motor safe state first

`setup()` SHALL call only `app_init()`, and `app_init()` SHALL call
`motor_init()` before any other initialization.
`motor_init()` SHALL follow the shield's safe initialization order: OE (active
low) high, all four PWM pins output and low, shift out and latch `0x00`, then
OE low. `motor_stop()` SHALL drive all four PWM pins low and latch `0x00`.

#### Scenario: Safe-state order

- **WHEN** a host test calls `motor_init()` on a freshly reset mock
- **THEN** the GPIO history shows OE written high before any PWM or shift-register write, OE written low last, all four PWM pins low, and the eight data bits shifted for the latched byte are all 0

#### Scenario: Motor init comes first at boot

- **WHEN** a host test calls `app_init()` on a freshly reset mock
- **THEN** the first entry in the GPIO history is the OE pin written high

#### Scenario: Stop

- **WHEN** `motor_stop()` is called after `motor_init()`
- **THEN** all four PWM pins read low and a latch pulse with all-zero data follows

#### Scenario: HIL: No twitch

- **WHEN** the board powers up, resets, or finishes an upload with motors connected
- **THEN** no motor moves or twitches

### Requirement: Boot sequence

After `motor_init()`, `app_init()` SHALL initialize the debug log port at
`CONFIG_LOG_BAUD` and the link UART at `CONFIG_UART_BAUD`, log
`ATmega firmware starting`, initialize `telemetry` and then `uart_if`, log one
`<module>: OK` or `<module>: FAIL` line for each, log the summary line, and
return true only when every module initialized. `loop()` SHALL run whatever
`app_init()` returned.

#### Scenario: Boot log order

- **WHEN** a host test calls `app_init()` with the stub modules
- **THEN** it returns true, the link UART is opened at 115200 baud, and the captured log is exactly the lines `ATmega firmware starting`, `telemetry: OK`, `uart_if: OK`, `ATmega firmware initialized — all subsystems ready`

#### Scenario: HIL: Boot log

- **WHEN** the board boots with a USB-serial adapter on the debug log port
- **THEN** init status lines appear, ending with `ATmega firmware initialized — all subsystems ready`, and no reset loop follows

### Requirement: Init failure summary

The summary line SHALL be `ATmega firmware initialized — all subsystems ready`
when no module failed and `ATmega firmware initialized — N subsystem(s) FAILED`
(N in decimal) otherwise.

#### Scenario: Failure summary

- **WHEN** `app_log_summary(2)` is called
- **THEN** the log capture holds `ATmega firmware initialized — 2 subsystem(s) FAILED` followed by `\r\n`

### Requirement: Non-blocking main loop

`loop()` SHALL call only `app_loop_once()`, which SHALL call every module's
poll function once and return without blocking.

#### Scenario: Loop pass does not wait

- **GIVEN** the mock clock is at 500 ms
- **WHEN** `app_loop_once()` is called
- **THEN** `now_ms()` still returns 500

#### Scenario: HIL: Long run

- **WHEN** the firmware runs for 60 s
- **THEN** no reset occurs

### Requirement: Module stubs

`telemetry` and `uart_if` SHALL each expose a documented `<module>_init()`
that returns true and a `<module>_poll()` that does nothing yet, with a
`// TODO(<change>):` marker naming the change that replaces it:
`add-battery-telemetry` for `telemetry`, `add-atmega-command-handler` for
`uart_if`.

#### Scenario: Stub init succeeds

- **WHEN** a host test calls `telemetry_init()` and `uart_if_init()`
- **THEN** both return true

### Requirement: Utility functions

`obsidian::utils` SHALL provide bit set/clear/toggle/test on `uint32_t`,
`int32_t` clamping, fixed-width hex formatting, unsigned decimal formatting,
and logging of flash-resident strings, each covered by a test that fails if
the implementation is wrong. No function SHALL use the heap, floating point
or `std::`.

#### Scenario: Hex formatting

- **WHEN** `format_hex(0x1A2B, buf)` is called
- **THEN** `buf` holds `0x00001A2B`

#### Scenario: Flash-string log

- **WHEN** `log_println_P(PSTR("hi"))` is called on the host
- **THEN** the mock log capture holds `hi\r\n` and the UART TX capture is empty
