# Design

## Context

Requires `add-xiao-foundation` and `add-uart-protocol`; its HIL checks also
need `add-atmega-command-handler` on the ATmega. From the foundation: the HAL
(`hal::now_ms`, `hal::uart_init`, `hal::uart_read`, `hal::uart_write`,
`hal::log_write`), the mock (`mock::set_now_ms`, `mock::uart_baud`,
`mock::uart_inject_rx`, `mock::uart_tx_data`, `mock::uart_tx_len`,
`mock::uart_tx_clear`, `mock::log_len`, `mock::log_data`; 256-byte RX and TX
buffers, 512-byte log buffer), `utils::log_println` (ends lines with `\n`),
`utils::clamp_i32`, and `app.cpp` (`app_init`, `app_loop_once`). From
`add-uart-protocol`: `firmware/shared/protocol.h`. This change edits
`app.cpp`, never `main.cpp`. Pins: "UART Link" in
`docs/hardware/xiao-esp32s3-sense.md`.

## Goals / Non-Goals

**Goals:**
- The same transport API (`uart_if`) as the ATmega.
- Every timing behavior testable with the mock clock; nothing blocks.

**Non-Goals:**
- New FreeRTOS tasks or timers: `link_mgr_poll()` runs from the main loop.

## Decisions

### D1. Transport — `firmware/xiao/include/uart_if.h` (replaces the stub API)

```cpp
struct uart_frame_t { uint8_t cmd; uint8_t len; uint8_t payload[PROTOCOL_MAX_PAYLOAD]; };
bool     uart_if_init();                     // parser init, error count 0; returns hal::uart_init(CONFIG_UART_BAUD)
bool     uart_if_receive(uart_frame_t* out); // non-blocking; true when a frame is ready
bool     uart_if_send(uint8_t cmd, const uint8_t* payload, uint8_t len);  // false if build fails
uint16_t uart_if_error_count();              // frames discarded since init (saturates at 0xFFFF)
```

Behavior is identical to the ATmega transport: `uart_if_poll()` is removed
(planner decision) and callers loop on `uart_if_receive`, which reads one
byte at a time with `hal::uart_read(&b, 1, 0)` until a frame is ready or no
byte is waiting. It records the time of the last byte; when the parser is
busy and `hal::now_ms() - last_byte_ms >= PROTOCOL_INTERBYTE_TIMEOUT_MS` it
calls `protocol_parser_timeout()` and counts an error. A
`PROTOCOL_PARSE_ERROR` also counts an error. `uart_if_send` builds into a
`PROTOCOL_MAX_FRAME` stack buffer with `protocol_build_frame` and writes it
with `hal::uart_write`. Unlike the ATmega, the XIAO's `uart_if_init` keeps the
foundation stub's `hal::uart_init(CONFIG_UART_BAUD)` call.

`app_loop_once()` in `firmware/xiao/src/app.cpp` drops its `uart_if_poll()`
call in the same task (it becomes `wifi_mgr_poll();`). The foundation test
`test_stubs_uart_if_init` is deleted from `firmware/xiao/test/test_stubs.cpp`
and `test_main.cpp`; its baud check moves to `test_uart_if_init_opens_link_uart`.

### D2. Link manager — `firmware/xiao/include/link_mgr.h`, `src/link_mgr.cpp`

```cpp
struct link_battery_t { uint16_t voltage_mv; int16_t current_ma; uint8_t flags; bool stale; };
bool link_mgr_init();                                   // uart_if_init(); resets all state; returns uart_if_init()'s result
void link_mgr_poll();
void link_mgr_set_drive(int16_t thrust, int16_t strafe, int16_t yaw, int16_t gimbal);  // clamps to ±1000
void link_mgr_send_stop();                              // send STOP now; drive zero
bool link_mgr_is_up();
bool link_mgr_get_battery(link_battery_t* out);         // false if no TELEMETRY since init
```

File-static state, all reset by `link_mgr_init()`: `protocol_drive_t drive`
(zeros), `bool up`, `bool mismatch`, `bool rx_seen`, `uint32_t last_rx_ms`,
`bool hello_sent`, `uint32_t last_hello_ms`, `bool tick_sent`,
`uint32_t last_tick_ms`, `bool have_battery`, `protocol_telemetry_t battery`,
`uint16_t telemetry_count`, `uint32_t last_telemetry_log_ms`, and `status` (an enum `DOWN`, `UP`, `MISMATCH`; starts `DOWN`).

`link_mgr_poll()` steps, with `now = hal::now_ms()`:
1. (task 2.2) Drain `uart_if_receive`. For each frame with
   `cmd >= PROTOCOL_UPLINK_FIRST`: a `HELLO_ACK` (LEN 2) whose status byte is
   `VERSION_MISMATCH` sets `mismatch = true` and is not activity; a
   `HELLO_ACK` with `OK` clears `mismatch`, sets `rx_seen = true` and
   `last_rx_ms = now`. Any other uplink frame sets `rx_seen = true` and
   `last_rx_ms = now`; a `TELEMETRY` with LEN 5 is decoded into `battery`
   and counted (task 2.3: `telemetry_count++`; on the first one since init,
   also `last_telemetry_log_ms = now`), then `have_battery = true`. Downlink
   IDs are ignored.
2. `up = !mismatch && rx_seen && now - last_rx_ms < CONFIG_LINK_WATCHDOG_MS`.
   New status = `MISMATCH` if `mismatch`, else `UP` if `up`, else `DOWN`. If
   it differs from `status`, log exactly one line with `utils::log_println`:
   `link up`, `link down` or `link version mismatch`, and store it.
3. If `!up` and (`!hello_sent || now - last_hello_ms >= CONFIG_LINK_HELLO_RETRY_MS`):
   send `HELLO {PROTOCOL_VERSION}`, `hello_sent = true`, `last_hello_ms = now`.
4. If `!tick_sent || now - last_tick_ms >= CONFIG_LINK_CONTROL_TICK_MS`: send
   `DRIVE` with the stored drive (`protocol_encode_drive`),
   `tick_sent = true`, `last_tick_ms = now`.
5. (task 2.3) If `have_battery` and
   `now - last_telemetry_log_ms >= CONFIG_LINK_TELEMETRY_LOG_MS`: log one
   line, then `telemetry_count = 0`, `last_telemetry_log_ms = now`. The line
   is `telemetry <count> <voltage_mv> <current_ma> <flags>` then `\n`, built
   in a 48-byte stack buffer: decimals from `utils::format_u32` (for a
   negative current, write `-` and then the magnitude), flags from
   `utils::format_hex` (`0x` + 8 digits), fields separated by one space.
   Example: `telemetry 10 11800 -1500 0x00000003`.

In task 2.1 step 1 is not implemented yet, so `rx_seen` stays false and the
link stays down. `link_mgr_set_drive` clamps each field with
`utils::clamp_i32(v, PROTOCOL_DRIVE_MIN, PROTOCOL_DRIVE_MAX)`.
`link_mgr_send_stop` sends `STOP` (LEN 0) immediately and zeroes the drive.
`link_mgr_get_battery` returns false while `!have_battery`; otherwise it
copies `battery` into `out` with `stale = !up` and returns true.

Config additions in `firmware/xiao/include/config.h` (task 2.1):
`CONFIG_LINK_CONTROL_TICK_MS 10`, `CONFIG_LINK_HELLO_RETRY_MS 1000`,
`CONFIG_LINK_WATCHDOG_MS 500`, `CONFIG_LINK_TELEMETRY_LOG_MS 1000`. Append `+<link_mgr.cpp>` to
`build_src_filter` in `firmware/xiao/platformio.ini` (never remove entries).

### D3. App wiring — `firmware/xiao/src/app.cpp`

In `app_init()`, step 3 calls `link_mgr_init()` in place of `uart_if_init()`
and logs `link_mgr: ` then `OK` or `FAIL`. `app_loop_once()` becomes
`wifi_mgr_poll(); link_mgr_poll();`. In `firmware/xiao/test/test_app.cpp`,
`test_app_init_logs_in_order` expects
`"XIAO firmware starting\nwifi_mgr: OK\nlink_mgr: OK\nXIAO firmware initialized — all subsystems ready\n"`,
and `test_app_loop_once_does_not_wait` calls `link_mgr_init()` before
`set_now_ms(500)` so link state left by earlier tests cannot log.

### D4. Tests (Unity, env `test_xiao_esp32s3`)

Tests set the clock with `mock::set_now_ms` and build injected frames with
`protocol_build_frame`. Each test calls `link_mgr_init()` (or
`uart_if_init()`) first: module state is file-static. Every test is
registered with `RUN_TEST` in `test/test_main.cpp`.

`test_link_mgr.cpp` has a file-static helper
`static uint16_t take_tx_frames(uint8_t cmd, protocol_drive_t* last_drive)`:
it parses `mock::uart_tx_data()` with a fresh `protocol_parser_t`, counts the
frames whose CMD is `cmd`, decodes the last `DRIVE` payload into
`last_drive` when it is not null, calls `mock::uart_tx_clear()` and returns
the count. Tests that poll over a long span call it after every poll, so the
256-byte TX buffer never fills.

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test/test_uart_if.cpp` | `test_uart_if_init_opens_link_uart`, `test_uart_if_receive_frame`, `test_uart_if_two_frames_one_read`, `test_uart_if_interbyte_timeout`, `test_uart_if_send_builds_frame` |
| 2.1 | `test/test_link_mgr.cpp` | `test_link_mgr_hello_on_first_poll`, `test_link_mgr_hello_retry_1hz`, `test_link_mgr_drive_tick_10ms`, `test_link_mgr_drive_clamping`, `test_link_mgr_send_stop`, `test_link_mgr_poll_does_not_block` |
| 2.2 | `test/test_link_mgr.cpp` | `test_link_mgr_up_on_uplink_frame`, `test_link_mgr_down_after_watchdog`, `test_link_mgr_battery_stored`, `test_link_mgr_battery_stale_when_down`, `test_link_mgr_version_mismatch_keeps_down` |
| 2.3 | `test/test_link_mgr.cpp` | `test_link_mgr_telemetry_log_1hz` |

Notes (values from the `xiao-link-manager` spec):
- `test_uart_if_init_opens_link_uart`: `uart_if_init()` returns true and `mock::uart_baud() == 115200`.
- `test_uart_if_interbyte_timeout`: inject the first 4 bytes of a frame at
  t = 0, call `uart_if_receive` (false), set t = 10, call it again (false),
  expect `uart_if_error_count() == 1`, then a full valid frame is received.
- `test_link_mgr_hello_on_first_poll`: one poll at t = 0 sends one `HELLO {0x01}` and one all-zero `DRIVE`.
- `test_link_mgr_hello_retry_1hz`: poll every 1 ms for t = 0..2499 → 3 HELLO frames.
- `test_link_mgr_drive_tick_10ms`: poll every 1 ms for t = 0..99 → 10 DRIVE frames.
- `test_link_mgr_drive_clamping`: `link_mgr_set_drive(5000, -5000, 7, 0)`, poll at t = 0 → DRIVE {1000, −1000, 7, 0}.
- `test_link_mgr_send_stop`: set drive {100, 0, 0, 0}, poll at t = 0, take frames, `link_mgr_send_stop()` → one STOP frame; poll at t = 10 → DRIVE all zeros.
- `test_link_mgr_poll_does_not_block`: poll at t = 0 with no RX bytes; `now_ms()` is still 0.
- `test_link_mgr_up_on_uplink_frame`: inject TELEMETRY, poll → `link_mgr_is_up()`, and the log contains `link up\n`.
- `test_link_mgr_down_after_watchdog`: TELEMETRY polled at t = 0; poll at t = 499 → up; poll at t = 500 → down.
- `test_link_mgr_battery_stored`: TELEMETRY {11800, 1500, 0x01}, poll → `get_battery` true with those values, `stale == false`.
- `test_link_mgr_battery_stale_when_down`: as above, then poll at t = 500 → `get_battery` true, same values, `stale == true`.
- `test_link_mgr_version_mismatch_keeps_down`: inject `HELLO_ACK {0x02, 0x04}`, poll; inject TELEMETRY, poll → `link_mgr_is_up()` is false.
- `test_link_mgr_telemetry_log_1hz`: inject TELEMETRY {11800, −1500, 0x03} and poll at t = 0, 100, …, 900 (taking TX frames after each poll); poll at t = 1000 with no frame → the log contains `telemetry 10 11800 -1500 0x00000003\n` exactly once.

## Risks / Trade-offs

- [`DRIVE` is sent even while the link is down] → intended: the ATmega's
  motion timeout clears as soon as frames get through, and it keeps the
  logic simple. The drive is zero until a later feature sets it.
- [No retransmission] → harmless: `DRIVE` repeats at 100 Hz.

## Open Questions

None.
