# xiao-hal Specification

## Purpose

The XIAO hardware abstraction: the boundary between module logic and ESP-IDF,
plus a host mock so every module's logic builds and is tested on the PC.

## Requirements

### Requirement: ESP-IDF stays behind the HAL and adapters

XIAO code SHALL include ESP-IDF or FreeRTOS headers only in `src/hal/hal.cpp`,
`src/main.cpp` and `src/<module>_idf.cpp` adapters, and only inside
`#ifdef ESP_PLATFORM`. Module logic SHALL live in `src/<module>.cpp` and build
on the host; adapters hold only thin calls into ESP-IDF.

#### Scenario: Module compiles on the host

- **WHEN** the `test_xiao_esp32s3` environment builds a module listed in its `build_src_filter`
- **THEN** it compiles and links with `-DUNIT_TEST` against the mock HAL and no ESP-IDF headers, without `hal.cpp`, `main.cpp` or any `_idf.cpp` file

#### Scenario: Headers stay host-safe

- **WHEN** the host test build includes any header from `firmware/xiao/include/`
- **THEN** that header pulls in no ESP-IDF or FreeRTOS header

#### Scenario: Adapter stays on the board

- **WHEN** a module needs an ESP-IDF API that `obsidian::hal` does not wrap
- **THEN** the call sits in `src/<module>_idf.cpp` inside `#ifdef ESP_PLATFORM`, and that file is not in `build_src_filter`

### Requirement: Mock clock

The mock HAL SHALL keep a millisecond clock that tests can set and advance.
`delay_ms(n)` on the mock SHALL advance `now_ms()` by exactly `n` and return
immediately.

#### Scenario: Delay advances the clock

- **GIVEN** the mock clock is at 1000 ms
- **WHEN** `delay_ms(25)` is called
- **THEN** `now_ms()` returns 1025

### Requirement: Log output through the HAL

All console output SHALL go through `hal::log_write`. The mock SHALL capture
written bytes, in order, for tests to read and clear.

#### Scenario: Log bytes are captured

- **WHEN** `log_write` is called with `ab` and then with `c`
- **THEN** the mock's log capture holds exactly `abc`

### Requirement: Mock link UART

The mock HAL SHALL keep separate TX-capture and RX-inject buffers. Bytes passed
to `uart_write` SHALL be readable by the test; bytes injected into RX SHALL be
returned by `uart_read` in order. `uart_read` with `timeout_ms = 0` SHALL
never block, on the mock or on hardware.

#### Scenario: Injected bytes are read back

- **WHEN** a test injects bytes `01 02 03` and calls `uart_read(buf, 8, 0)`
- **THEN** it returns 3 and `buf` starts with `01 02 03`

#### Scenario: Writes are captured

- **WHEN** a module calls `uart_write` with 4 bytes
- **THEN** the mock's TX capture holds exactly those 4 bytes and nothing is echoed into RX

#### Scenario: HIL: Real UART initializes

- **WHEN** the firmware calls `uart_init(CONFIG_UART_BAUD)` on the board
- **THEN** the link UART is configured on the pins in the hardware page and no error is logged

### Requirement: UART writes never wait

`uart_write` SHALL return the number of bytes it accepted and SHALL NOT wait
for buffer space, on the mock or on hardware. Bytes that do not fit SHALL be
dropped, and the caller SHALL see a return value smaller than `len`.

#### Scenario: Full TX buffer

- **GIVEN** the mock's 256-byte TX capture is empty
- **WHEN** `uart_write` is called with 300 bytes
- **THEN** it returns 256 and the capture holds the first 256 bytes

### Requirement: Critical sections

The HAL SHALL provide `hal::critical_enter()` and `hal::critical_exit()`, one
shared critical section usable from any task, so the main loop and ESP-IDF
tasks (such as the HTTP server's) can share small structs. Code SHALL hold it
only to copy plain data: never to log, wait, or call another module or
ESP-IDF. The mock SHALL count the current depth and the number of entries.

#### Scenario: Mock tracks depth

- **WHEN** a host test calls `critical_enter()` and then `critical_exit()`
- **THEN** the mock's depth is 1 between the calls and 0 after, and its entry count went up by one

#### Scenario: HIL: Shared between tasks

- **WHEN** a browser polls `/status` several times a second for a minute
- **THEN** the XIAO neither panics nor resets and the link stays up
