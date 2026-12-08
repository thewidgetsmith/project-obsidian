# xiao-runtime Specification

## Purpose

The XIAO firmware skeleton: a clean build, a host-tested boot sequence that
brings up every module, a main loop that never blocks, and the shared utility
functions.

## Requirements

### Requirement: Clean build and checks

The `xiao_esp32s3` build SHALL produce `.pio/build/xiao_esp32s3/firmware.elf`
with `-Wall -Wextra -Werror` and no warnings, and `tools/run-checks.sh xiao` SHALL
print `VERIFY PASS`.

#### Scenario: Verify the board

- **WHEN** `tools/run-checks.sh xiao --all-files` runs on the finished tree
- **THEN** the format, rules, lint, build and test steps all print `PASS`

### Requirement: Console on USB-Serial-JTAG

Logs SHALL go to the USB-Serial-JTAG console, and ESP-IDF SHALL NOT mirror the
console onto UART0, whose default pins carry the ATmega link (see "UART Link"
in `docs/hardware/xiao-esp32s3-sense.md`). The boot ROM's banner on those pins
at reset cannot be turned off without burning an eFuse, which this change does
not do; the link receiver tolerates it.

#### Scenario: HIL: Boot log

- **WHEN** the board boots with USB connected
- **THEN** init status lines appear on the USB console, ending with `XIAO firmware initialized — all subsystems ready`

### Requirement: Boot sequence

`app_init()` SHALL log `XIAO firmware starting`, initialize `wifi_mgr` and
then `uart_if`, log one `<module>: OK` or `<module>: FAIL` line for each, log
the summary line from `app_format_summary`, and return true only when every
module initialized. `app_main` SHALL call `app_init()` once, SHALL enter the
main loop whatever it returned, and SHALL NOT return.

#### Scenario: Boot log order

- **WHEN** a host test calls `app_init()` with the stub modules
- **THEN** it returns true and the captured log is exactly the four lines `XIAO firmware starting`, `wifi_mgr: OK`, `uart_if: OK`, `XIAO firmware initialized — all subsystems ready`

#### Scenario: HIL: Stubs initialize

- **WHEN** the firmware boots
- **THEN** `wifi_mgr` and `uart_if` report `OK` and no panic or reset follows

### Requirement: Init failure summary

The summary line SHALL be `XIAO firmware initialized — all subsystems ready`
when no module failed, and `XIAO firmware initialized — N subsystem(s) FAILED`
(N in decimal) otherwise.

#### Scenario: All modules OK

- **WHEN** `app_format_summary(0, buf, 64)` is called
- **THEN** `buf` holds `XIAO firmware initialized — all subsystems ready`

#### Scenario: Two modules failed

- **WHEN** `app_format_summary(2, buf, 64)` is called
- **THEN** `buf` holds `XIAO firmware initialized — 2 subsystem(s) FAILED`

### Requirement: Non-blocking main loop

`app_loop_once()` SHALL call every module's poll function once and return
without waiting. The main loop SHALL call it and then yield to FreeRTOS for
`CONFIG_LOOP_PERIOD_MS`, and for at least one tick even if that period is
shorter than a tick, so the task watchdog never fires. Module code SHALL NOT
block.

#### Scenario: Loop pass does not wait

- **GIVEN** the mock clock is at 500 ms
- **WHEN** `app_loop_once()` is called
- **THEN** `now_ms()` still returns 500

#### Scenario: HIL: Long run

- **WHEN** the firmware runs for 60 s
- **THEN** no reset, no task-watchdog message and no core dump appear

### Requirement: Module stubs

`wifi_mgr` and `uart_if` SHALL each expose a documented `<module>_init()` and a
`<module>_poll()` that does nothing yet, with a `// TODO(<change-id>):` marker
where later changes add behavior. `wifi_mgr_init()` SHALL return true.
`uart_if_init()` SHALL open the link UART at `CONFIG_UART_BAUD` and return the
HAL's result.

#### Scenario: Stub init succeeds

- **WHEN** a host test calls `wifi_mgr_init()` and `uart_if_init()`
- **THEN** both return true and the mock reports the link UART opened at 115200 baud

### Requirement: Utility functions

`obsidian::utils` SHALL provide console logging through the HAL, bit
set/clear/toggle/test on `uint32_t`, `int32_t` clamping, fixed-width hex
formatting and unsigned decimal formatting, each covered by a test that fails
if the implementation is wrong.

#### Scenario: Log line

- **WHEN** `log_print("a: ")` and then `log_println("OK")` are called
- **THEN** the mock's log capture holds exactly `a: OK\n`

#### Scenario: Hex formatting

- **WHEN** `format_hex(0x1A2B, buf)` is called
- **THEN** `buf` holds `0x00001A2B`

#### Scenario: Clamp

- **WHEN** `clamp_i32(5000, -1000, 1000)` is called
- **THEN** it returns 1000
