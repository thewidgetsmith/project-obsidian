# Design

## Context

Requires `add-atmega-foundation` and `add-uart-protocol`. From the
foundation: the HAL (`hal::now_ms`, `hal::uart_read`, `hal::uart_write`,
`hal::log_write`), the mock (`mock::set_now_ms`, `mock::uart_inject_rx`,
`mock::uart_tx_data`, `mock::uart_tx_len`, `mock::uart_tx_clear`,
`mock::log_len`, `mock::log_data`; 128-byte RX, TX and log buffers),
`utils::log_print_P` / `log_println_P`, `motor_stop()`, and `app.cpp`
(`app_init`, `app_loop_once`). From `add-uart-protocol`:
`firmware/shared/protocol.h`. This change edits `app.cpp`, never `main.cpp`.
Pins: "UART Sharing" in `docs/hardware/atmega328p-arduino.md`.

## Goals / Non-Goals

**Goals:**
- The transport API (`uart_if`) the XIAO will share, so command logic is
  testable with injected frames.
- Every timing behavior testable with the mock clock.

**Non-Goals:**
- Driving motors or the servo from `DRIVE`; telemetry.

## Decisions

### D1. Transport — `firmware/atmega/include/uart_if.h` (replaces the stub API)

```cpp
struct uart_frame_t { uint8_t cmd; uint8_t len; uint8_t payload[PROTOCOL_MAX_PAYLOAD]; };
bool     uart_if_init();                     // parser init, error count 0; returns true
bool     uart_if_receive(uart_frame_t* out); // non-blocking; true when a frame is ready
bool     uart_if_send(uint8_t cmd, const uint8_t* payload, uint8_t len);  // false if build fails
uint16_t uart_if_error_count();              // frames discarded since init (saturates at 0xFFFF)
```

`uart_if_poll()` is removed (planner decision): callers loop on
`uart_if_receive`. `uart_if_receive` reads one byte at a time with
`hal::uart_read(&b, 1, 0)` until a frame is ready or no byte is waiting, so no
bytes after a frame are lost. It records the time of the last byte; when the
parser is busy and `hal::now_ms() - last_byte_ms >= PROTOCOL_INTERBYTE_TIMEOUT_MS`
it calls `protocol_parser_timeout()` and counts an error. A
`PROTOCOL_PARSE_ERROR` also counts an error. `uart_if_send` builds into a
`PROTOCOL_MAX_FRAME` stack buffer with `protocol_build_frame` and writes it
with `hal::uart_write`. `uart_if_init` does not call `hal::uart_init`
(`app_init()` already did).

`app_loop_once()` in `firmware/atmega/src/app.cpp` drops its `uart_if_poll()`
call in the same task (it becomes `telemetry_poll();`). The foundation test
`test_stubs_uart_if_init` is deleted from `firmware/atmega/test/test_stubs.cpp`
and `test_main.cpp`; `test_stubs_telemetry_init` stays.

### D2. Command handler — `firmware/atmega/include/cmd_handler.h`, `src/cmd_handler.cpp`

```cpp
bool    cmd_handler_init();                          // uart_if_init(); timed out; drive zero; returns uart_if_init()'s result
void    cmd_handler_poll();                          // drain frames, dispatch, then timeout check
void    cmd_handler_get_drive(protocol_drive_t* out);
bool    cmd_handler_is_timed_out();
uint8_t cmd_handler_gimbal_angle(int16_t gimbal);    // 90 + (int32_t)gimbal * 90 / 1000
```

File-static state: `protocol_drive_t drive`, `bool timed_out`,
`uint32_t last_cmd_ms`, `bool cmd_logged`, `uint32_t last_log_ms`.
`cmd_handler_init()` resets all of them (drive zero, `timed_out = true`,
`last_cmd_ms = now`, `cmd_logged = false`, `last_log_ms = 0`), so each test
starts clean.

Dispatch, one reply per frame (`uart_if_send`):
- `HELLO` with LEN 1 → `HELLO_ACK {PROTOCOL_VERSION, OK}` when the payload
  byte equals `PROTOCOL_VERSION`, else `{PROTOCOL_VERSION, VERSION_MISMATCH}`.
- `DRIVE` with LEN 8 → decode; if every field is in
  `PROTOCOL_DRIVE_MIN..PROTOCOL_DRIVE_MAX`: store, `last_cmd_ms = now`,
  `timed_out = false`, `ACK {DRIVE, OK}`; else `ACK {DRIVE, RANGE_ERROR}` and
  keep the stored drive.
- `STOP` with LEN 0 → zero the drive, `motor_stop()`, `last_cmd_ms = now`,
  `timed_out = false`, `ACK {STOP, OK}`.
- `HELLO`, `DRIVE` or `STOP` with any other LEN → `ACK {cmd, RANGE_ERROR}`
  (planner decision).
- Anything else → `ACK {cmd, UNKNOWN_COMMAND}`.

Timeout (task 2.2), after the frames are drained: if
`!timed_out && now - last_cmd_ms >= CONFIG_MOTION_TIMEOUT_MS` → zero the
drive, `motor_stop()`, `timed_out = true`, and log `motion timeout\r\n`.

Logging (task 2.2), debug log port only, never `hal::uart_write`. Exact text
(planner decision; `XX` is two upper-case hex digits written by a file-static
`log_hex2(uint8_t)` helper through `hal::log_write`):
- Before dispatching a frame, if `!cmd_logged || now - last_log_ms >= CONFIG_CMD_LOG_INTERVAL_MS`:
  `cmd XX\r\n` (8 bytes) with the frame's CMD; `cmd_logged = true`, `last_log_ms = now`.
- After sending each `ACK` (not `HELLO_ACK`): `ack XX YY\r\n` (11 bytes), cmd then status.
- On the timeout transition: `motion timeout\r\n` (16 bytes), once.
- `cmd_handler_poll` with no frames and no timeout transition logs nothing.

Config additions in `firmware/atmega/include/config.h` (task 2.1):
`CONFIG_MOTION_TIMEOUT_MS 100`, `CONFIG_CMD_LOG_INTERVAL_MS 100`.
Append `+<cmd_handler.cpp>` to `build_src_filter` in
`firmware/atmega/platformio.ini` (never remove entries).

### D3. App wiring — `firmware/atmega/src/app.cpp`

In `app_init()`, step 5 calls `cmd_handler_init()` in place of
`uart_if_init()` and logs `cmd_handler: ` then `OK` or `FAIL`. Order stays:
`motor_init()`, HAL inits, starting line, `telemetry`, `cmd_handler`, summary.
`app_loop_once()` becomes `cmd_handler_poll(); telemetry_poll();`.
`test_app_init_logs_in_order` in `firmware/atmega/test/test_app.cpp` expects
`"ATmega firmware starting\r\ntelemetry: OK\r\ncmd_handler: OK\r\nATmega firmware initialized — all subsystems ready\r\n"`
(112 bytes; fits the 128-byte log buffer). `test_app_loop_once_does_not_wait`
calls `cmd_handler_init()` before `set_now_ms(500)`, so handler state left by
earlier tests cannot log `motion timeout`.

### D4. Tests (Unity, env `test_atmega328p`)

Tests set the clock with `mock::set_now_ms` and build injected frames with
`protocol_build_frame`. Each test calls `cmd_handler_init()` (or
`uart_if_init()`) first: module state is file-static and survives between
tests. Every test is registered with `RUN_TEST` in `test/test_main.cpp`.

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test/test_uart_if.cpp` | `test_uart_if_receive_frame`, `test_uart_if_two_frames_one_read`, `test_uart_if_interbyte_timeout`, `test_uart_if_send_builds_frame` |
| 2.1 | `test/test_cmd_handler.cpp` | `test_cmd_handler_starts_timed_out`, `test_cmd_handler_drive_stored_and_acked`, `test_cmd_handler_drive_range_error_keeps_previous`, `test_cmd_handler_wrong_len_range_error`, `test_cmd_handler_unknown_command`, `test_cmd_handler_reserved_id_unknown`, `test_cmd_handler_stop_zeroes`, `test_cmd_handler_hello_ack_ok`, `test_cmd_handler_hello_ack_mismatch`, `test_cmd_handler_gimbal_angle` |
| 2.2 | `test/test_cmd_handler.cpp` | `test_cmd_handler_no_timeout_at_99ms`, `test_cmd_handler_timeout_at_100ms`, `test_cmd_handler_log_rate_limited` |

Notes (values from the `atmega-command-handler` and `uart-protocol` specs):
- `test_uart_if_two_frames_one_read`: inject two frames in one
  `uart_inject_rx` call; two `uart_if_receive` calls each return one frame.
- `test_uart_if_interbyte_timeout`: inject the first 4 bytes of a frame at
  t = 0, call `uart_if_receive` (false), set t = 10, call it again (false),
  expect `uart_if_error_count() == 1`, then a full valid frame is received.
- `test_cmd_handler_wrong_len_range_error`: `DRIVE` with LEN 6 →
  `ACK {0x01, 0x03}` and the stored drive unchanged.
- `test_cmd_handler_unknown_command`: CMD 0x10 → `ACK {0x10, 0x02}`.
- `test_cmd_handler_reserved_id_unknown`: CMD 0x03, LEN 0 → `ACK {0x03, 0x02}`
  (the `uart-protocol` "Unknown command from a newer peer" scenario).
- `test_cmd_handler_drive_range_error_keeps_previous`: store {500, 0, 0, 0},
  then `DRIVE {1001, 0, 0, 0}` → `ACK {0x01, 0x03}`, drive still {500, 0, 0, 0}.
- `test_cmd_handler_hello_ack_mismatch`: `HELLO {0x02}` → `HELLO_ACK {0x01, 0x04}`.
- `test_cmd_handler_gimbal_angle`: −1000 → 0, 0 → 90, 1000 → 180.
- `test_cmd_handler_timeout_at_100ms`: valid DRIVE at t = 0; `mock::log_clear()`;
  poll at t = 100 → timed out, `cmd_handler_get_drive` returns all zeros, and
  the log is exactly `motion timeout\r\n`; a second poll at t = 101 logs nothing more.
- `test_cmd_handler_log_rate_limited`: at t = 0 inject 5 valid DRIVE frames
  (13 bytes each, 65 bytes) and poll; at t = 50 inject 5 more and poll. Expect
  `mock::log_len() == 118` (one `cmd 01` line + ten `ack 01 00` lines) and
  `mock::uart_tx_len() == 70` (ten 7-byte ACK frames, each parsing as
  `ACK {0x01, 0x00}`). Injecting in two batches keeps RX under 128 bytes.

## Risks / Trade-offs

- [ATmega debug logging blocks ~87 µs per byte] → command lines are
  rate-limited to one per 100 ms; an `ack` line is 11 bytes (~1 ms). At
  100 Hz that is ~10 % of the loop; acceptable until the kinematics change,
  which may drop the per-ACK line.
- [No retransmission] → harmless: the XIAO repeats `DRIVE` at 100 Hz.

## Open Questions

None.
