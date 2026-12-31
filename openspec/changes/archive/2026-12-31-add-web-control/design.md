# Design

## Context

Requires `add-web-server` (archived first). From it and earlier changes:
`hal::critical_enter` / `hal::critical_exit` and the mock's
`critical_depth` / `critical_enter_count`; `web_server` (`web_server_init`,
`web_server_poll`, `web_server_status_json(bool ctl, …)`, file-static
`g_started`, `g_last_snapshot_ms`); the adapter `src/web_server_idf.cpp`
(file-static `httpd_handle_t s_server`, `web_server_idf_start` with
`HTTPD_DEFAULT_CONFIG()`); the network mock (`test/test_mock_net.h`,
namespace `mock_net`); `link_mgr` (`link_mgr_set_drive`, `link_mgr_send_stop`,
`link_mgr_is_up`, `link_mgr_init`, `link_mgr_poll`); `test_link_mgr.cpp`'s
`take_tx_frames` helper (copied, not shared); `protocol.h`
(`PROTOCOL_DRIVE_MIN`/`MAX`, `PROTOCOL_CMD_DRIVE`, `PROTOCOL_CMD_STOP`,
`PROTOCOL_CMD_TELEMETRY`). ESP-IDF 6.1; WebSocket support is part of
`esp_http_server`. Layout rules: `docs/reference/layout-xiao.md`.

Part 3 of 5 of roadmap 004.

## Goals / Non-Goals

**Goals:**
- Every rule (grammar, slot, mailbox, timeout, push timing) host-tested.
- The server's task only parses and stores; only the main loop calls
  `link_mgr` and logs.
- Adding a command later is one enum value, one table row and one `case`.

**Non-Goals:**
- New FreeRTOS tasks or timers of our own (`esp_http_server`'s task does the
  socket work, allowed since `add-web-server`).
- Viewer (non-controlling) connections, authentication, or a hand-over of
  the controller slot.

## Decisions

### D1. Configuration — `firmware/xiao/include/config.h`

New section `// ─── Web control ───` after "Web server":

```cpp
#define CONFIG_WEB_CMD_MAX_LEN 64          ///< Longest command frame (bytes)
#define CONFIG_WEB_CMD_VERB_MAX 8          ///< Longest verb (letters)
#define CONFIG_WEB_CMD_MAX_ARGS 4          ///< Most arguments any verb takes
#define CONFIG_WEB_WS_RX_MAX 128           ///< Largest WebSocket frame read; larger closes the socket
#define CONFIG_WEB_CONTROL_TIMEOUT_MS 300  ///< No valid command this long -> STOP
#define CONFIG_WEB_STATUS_PUSH_MS 500      ///< Status push period to the controller
#define CONFIG_WEB_WS_CLOSE_BUSY 4001      ///< Close code for a refused client
```

### D2. Command parser — `firmware/xiao/include/web_cmd.h`, `src/web_cmd.cpp`

```cpp
#include "config.h"

enum web_cmd_id_t : uint8_t { WEB_CMD_DRIVE = 0, WEB_CMD_STOP = 1, WEB_CMD_COUNT };
enum web_cmd_result_t : uint8_t { WEB_CMD_OK = 0, WEB_CMD_UNKNOWN = 1, WEB_CMD_BAD = 2 };

struct web_cmd_def_t { const char* verb; uint8_t argc; int32_t min; int32_t max; };
struct web_cmd_t { web_cmd_id_t id; uint8_t argc; int32_t args[CONFIG_WEB_CMD_MAX_ARGS]; };

const web_cmd_def_t* web_cmd_def(web_cmd_id_t id);  // nullptr when id >= WEB_CMD_COUNT
web_cmd_result_t web_cmd_parse(const char* text, size_t len, web_cmd_t* out);
```

The header comment says how to add a command: an id before `WEB_CMD_COUNT`,
a row at the same index in `kCommands`, and a `case` in `web_ctl`'s
`apply_command`.

`web_cmd.cpp`: `static const web_cmd_def_t kCommands[WEB_CMD_COUNT] = {
{"D", 4, PROTOCOL_DRIVE_MIN, PROTOCOL_DRIVE_MAX}, {"S", 0, 0, 0} };`
(include `protocol.h`).

`web_cmd_parse` (`text` need not be NUL-terminated), in order:
1. `len == 0` or `len > CONFIG_WEB_CMD_MAX_LEN` → `WEB_CMD_BAD`.
2. Trim trailing `' '`, `'\r'`, `'\n'` and leading `' '`. Empty → `WEB_CMD_BAD`.
3. Any remaining byte outside `0x20`–`0x7E` → `WEB_CMD_BAD`.
4. Split on runs of `' '` into tokens; more than `1 + CONFIG_WEB_CMD_MAX_ARGS`
   tokens → `WEB_CMD_BAD`.
5. The verb (token 0) must be 1 to `CONFIG_WEB_CMD_VERB_MAX` characters, each
   `'A'`–`'Z'`; else `WEB_CMD_BAD`.
6. Find the row whose `verb` equals it exactly; none → `WEB_CMD_UNKNOWN`
   (arguments are not checked).
7. The argument count must equal the row's `argc`; else `WEB_CMD_BAD`.
8. Each argument: optional `'-'`, then 1 to 6 digits, nothing else; its value
   must be within `[min, max]`; else `WEB_CMD_BAD`.
9. Fill `out` (`id`, `argc`, `args`) and return `WEB_CMD_OK`. `out` is
   written only on `WEB_CMD_OK`.

Append `+<web_cmd.cpp>` to `build_src_filter`.

### D3. Control state — `firmware/xiao/include/web_ctl.h`, `src/web_ctl.cpp`

```cpp
void     web_ctl_init();                                    // main loop
bool     web_ctl_on_open(int fd, uint32_t now_ms);          // any task; true = slot granted
void     web_ctl_on_frame(int fd, const char* text, size_t len, uint32_t now_ms);  // any task
void     web_ctl_on_close(int fd);                          // any task
int      web_ctl_controller_fd();                           // any task; -1 when none
uint16_t web_ctl_unknown_count();                           // any task
uint16_t web_ctl_bad_count();                               // any task
void     web_ctl_poll(uint32_t now_ms);                     // main loop only
```

File-static state, every access between `hal::critical_enter()` and
`hal::critical_exit()`, all reset by `web_ctl_init()`:
`int g_fd = -1`, `uint32_t g_last_cmd_ms = 0`, `bool g_timed_out = false`,
`bool g_have_cmd = false`, `web_cmd_t g_cmd`, `bool g_evt_connected`,
`bool g_evt_disconnected`, `uint8_t g_evt_refused` (saturates at 255),
`uint16_t g_unknown`, `uint16_t g_bad` (saturate at 0xFFFF).

Callbacks (task 2.1). None of them logs or calls `link_mgr`:
- `web_ctl_on_open(fd, now)`: if `g_fd >= 0`, `g_evt_refused++` and return
  false. Else `g_fd = fd`, `g_last_cmd_ms = now`, `g_timed_out = false`,
  `g_have_cmd = false`, `g_evt_connected = true`, return true.
- `web_ctl_on_frame(fd, text, len, now)`: parse into a local `web_cmd_t` with
  `web_cmd_parse` *before* entering the critical section. Then, inside it:
  if `fd != g_fd`, do nothing (not counted). `WEB_CMD_OK`: `g_cmd = local`,
  `g_have_cmd = true`, `g_last_cmd_ms = now`, `g_timed_out = false`.
  `WEB_CMD_UNKNOWN`: `g_unknown++`. `WEB_CMD_BAD`: `g_bad++`.
- `web_ctl_on_close(fd)`: if `fd == g_fd`: `g_fd = -1`, `g_have_cmd = false`,
  `g_evt_disconnected = true`.
- `web_ctl_controller_fd`, `web_ctl_unknown_count`, `web_ctl_bad_count`:
  read under the critical section.

`web_ctl_poll(now)` (task 2.2; in task 2.1 it is defined with an empty body
and a `// TODO(add-web-control 2.2)` marker):
1. In the critical section, copy to locals and clear: the three events, and
   `g_have_cmd`/`g_cmd`. Also there: if `g_fd >= 0 && !g_timed_out &&
   static_cast<int32_t>(now - g_last_cmd_ms) >= CONFIG_WEB_CONTROL_TIMEOUT_MS`,
   set `g_timed_out = true` and a local `timeout = true`. (The signed
   difference keeps a frame stamped a few ms after `now` by the server's task
   from looking like a timeout.)
2. Outside it, in this order:
   - disconnected: log `web: controller disconnected`, `link_mgr_send_stop()`.
   - connected: log `web: controller connected`.
   - refused: log `web: client refused` once per refusal.
   - timeout: log `web: control timeout`, `link_mgr_send_stop()`.
   - a command: `apply_command(cmd)` (file-static) with
     `switch (cmd.id)`: `WEB_CMD_DRIVE`: if `link_mgr_is_up()`,
     `link_mgr_set_drive(args[0], args[1], args[2], args[3])` (cast to
     `int16_t`; the parser already range-checked them), else
     `link_mgr_set_drive(0, 0, 0, 0)`. `WEB_CMD_STOP`: `link_mgr_send_stop()`.
     `WEB_CMD_COUNT`: nothing.

Append `+<web_ctl.cpp>` to `build_src_filter`.

### D4. Adapter API and fake — `firmware/xiao/include/web_server_idf.h`

Add:

```cpp
bool web_server_idf_send_text(int fd, const char* text, size_t len);  // queue a WebSocket text frame; false on error
```

Fake (`test/test_mock_net.cpp` / `.h`, namespace `mock_net`):

```cpp
void        set_ws_send_ok(bool ok);  // default true
uint16_t    ws_send_calls();          // since reset
int         last_ws_fd();             // -1 before the first call
const char* last_ws_text();           // "" before; copied, at most 255 bytes
```

### D5. Server integration — `firmware/xiao/src/web_server.cpp`

- New file-static `uint32_t g_last_push_ms`.
- `web_server_init()`: call `web_ctl_init()` first; set
  `g_last_push_ms = hal::now_ms()` next to `g_last_snapshot_ms`.
- `web_server_poll()`, after the snapshot step: `web_ctl_poll(now)`; then, if
  `now - g_last_push_ms >= CONFIG_WEB_STATUS_PUSH_MS`: `g_last_push_ms = now`;
  `fd = web_ctl_controller_fd()`; if `fd >= 0`, format
  `web_server_status_json(true, buf, CONFIG_WEB_STATUS_BUF_SIZE)` into a stack
  buffer and, when it returns more than 0, call
  `web_server_idf_send_text(fd, buf, n)`.

### D6. Adapter — `firmware/xiao/src/web_server_idf.cpp`, `firmware/xiao/sdkconfig.defaults`

`sdkconfig.defaults` gets `CONFIG_HTTPD_WS_SUPPORT=y`. The adapter adds
includes `"web_ctl.h"`, `"hal/hal.h"`, `<stdlib.h>`, `<string.h>`,
`"lwip/sockets.h"`.

- In `web_server_idf_start`: `cfg.close_fn = on_close;` before
  `httpd_start`, and register `/ws`: `httpd_uri_t ws = {}; ws.uri = "/ws";
  ws.method = HTTP_GET; ws.handler = ws_handler; ws.is_websocket = true;`.
- `static void on_close(httpd_handle_t hd, int fd)`:
  `web_ctl_on_close(fd); close(fd);` (with a `close_fn`, ESP-IDF leaves
  closing the socket to it).
- `static esp_err_t ws_handler(httpd_req_t* req)`:
  - `fd = httpd_req_to_sockfd(req)`.
  - `req->method == HTTP_GET` (handshake done): if
    `!web_ctl_on_open(fd, hal::now_ms())`, send a close frame: payload
    `{0x0F, 0xA1}` (4001 big-endian) followed by `controller busy`, type
    `HTTPD_WS_TYPE_CLOSE`, with `httpd_ws_send_frame(req, &frame)`, then
    `httpd_sess_trigger_close(req->handle, fd)`. Return `ESP_OK`.
  - Otherwise: `httpd_ws_frame_t f = {}; httpd_ws_recv_frame(req, &f, 0)` for
    the length; if `f.len > CONFIG_WEB_WS_RX_MAX` return `ESP_FAIL` (closes
    the socket); read it into `uint8_t buf[CONFIG_WEB_WS_RX_MAX]` with
    `f.payload = buf; httpd_ws_recv_frame(req, &f, f.len)`; if
    `f.type == HTTPD_WS_TYPE_TEXT`, call
    `web_ctl_on_frame(fd, reinterpret_cast<const char*>(buf), f.len, hal::now_ms())`.
    Return `ESP_OK`.
- `web_server_idf_send_text(fd, text, len)`: `malloc` a struct
  `{int fd; size_t len; char data[CONFIG_WEB_STATUS_BUF_SIZE];}` (false if
  `len > CONFIG_WEB_STATUS_BUF_SIZE` or `malloc` fails), copy, and
  `httpd_queue_work(s_server, ws_send_work, p)`; on failure `free` and return
  false. `ws_send_work(void* arg)`: a text `httpd_ws_frame_t` over `data`,
  `httpd_ws_send_frame_async(s_server, p->fd, &frame)`, then `free(arg)`.

If an ESP-IDF 6.1 name above differs, ask `researcher` for the 6.1 form of
the `ws_echo_server` example's calls; don't guess.

### D7. Tests (Unity, env `test_xiao_esp32s3`)

Every test is registered with `RUN_TEST` in `test/test_main.cpp`.
`test_web_ctl.cpp` has two file-static helpers:
- `take_tx_frames(uint8_t cmd, protocol_drive_t* last_drive)`, the same as in
  `test_link_mgr.cpp` (count frames with that CMD in `mock::uart_tx_data()`,
  decode the last DRIVE, clear TX, return the count);
- `bring_link_up()`: inject a TELEMETRY frame (`protocol_encode_telemetry`,
  `protocol_build_frame`, `mock::uart_inject_rx`) and call `link_mgr_poll()`.
Each test starts with `link_mgr_init(); web_ctl_init();` and passes the
current time explicitly. `send(fd, "…", now)` below means
`web_ctl_on_frame(fd, s, strlen(s), now)`.

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test/test_web_cmd.cpp` | `test_web_cmd_parse_drive`, `test_web_cmd_parse_stop`, `test_web_cmd_extra_spaces_and_newline`, `test_web_cmd_unknown_verb`, `test_web_cmd_wrong_arg_count`, `test_web_cmd_out_of_range`, `test_web_cmd_bad_number`, `test_web_cmd_lowercase_verb`, `test_web_cmd_empty_and_too_long`, `test_web_cmd_control_char`, `test_web_cmd_def_table` |
| 2.1 | `test/test_web_ctl.cpp` | `test_web_ctl_first_client_gets_slot`, `test_web_ctl_second_client_refused`, `test_web_ctl_slot_freed_on_close`, `test_web_ctl_frames_from_others_ignored`, `test_web_ctl_counts_unknown_and_bad`, `test_web_ctl_callbacks_quiet`, `test_web_ctl_callbacks_use_critical_section` |
| 2.2 | `test/test_web_ctl.cpp` | `test_web_ctl_drive_forwarded`, `test_web_ctl_drive_zero_when_link_down`, `test_web_ctl_stop_command`, `test_web_ctl_timeout_stops_once`, `test_web_ctl_commands_keep_alive`, `test_web_ctl_close_stops`, `test_web_ctl_logs_events`, `test_web_ctl_late_frame_no_timeout` |
| 3.1 | `test/test_net_mock.cpp` | `test_net_mock_ws_defaults` |
| 3.2 | `test/test_web_server.cpp` | `test_web_server_pushes_status_to_controller`, `test_web_server_no_push_without_controller`, `test_web_server_poll_runs_control` |

Notes:
- `test_web_cmd_parse_drive`: `"D 500 0 -200 0"` → OK, `WEB_CMD_DRIVE`, argc 4, {500, 0, −200, 0}.
- `test_web_cmd_parse_stop`: `"S"` → OK, `WEB_CMD_STOP`, argc 0.
- `test_web_cmd_extra_spaces_and_newline`: `"  D  1  2  3  4 \n"` → OK, {1, 2, 3, 4}.
- `test_web_cmd_unknown_verb`: `"L 1"` and `"LIGHT 1"` → UNKNOWN (a 9-letter verb such as `"HEADLIGHT"` is BAD: verbs are at most 8 letters).
- `test_web_cmd_wrong_arg_count`: `"D 500 0 -200"`, `"S 1"`, `"D 1 2 3 4 5"` → BAD.
- `test_web_cmd_out_of_range`: `"D 1001 0 0 0"`, `"D 0 0 0 -1001"` → BAD; `"D 1000 -1000 0 0"` → OK.
- `test_web_cmd_bad_number`: `"D 5 x 0 0"`, `"D +5 0 0 0"`, `"D 1234567 0 0 0"`, `"D - 0 0 0"` → BAD.
- `test_web_cmd_lowercase_verb`: `"d 1 2 3 4"`, `"TOOLONGVERB"` → BAD.
- `test_web_cmd_empty_and_too_long`: `""` (len 0), `"   "`, and 65 bytes of `'S'` → BAD.
- `test_web_cmd_control_char`: `"D 1 2 3 4\t"` and `"D 1\t2 3 4"` → BAD.
- `test_web_cmd_def_table`: `web_cmd_def(WEB_CMD_DRIVE)` is `{"D", 4, -1000, 1000}`,
  `web_cmd_def(WEB_CMD_STOP)` is `{"S", 0, …}`, `web_cmd_def(WEB_CMD_COUNT) == nullptr`.
- `test_web_ctl_first_client_gets_slot`: `on_open(5, 0)` true, `controller_fd() == 5`.
- `test_web_ctl_second_client_refused`: `on_open(5, 0)`, `on_open(6, 0)` false, `controller_fd() == 5`.
- `test_web_ctl_slot_freed_on_close`: `on_open(5)`, `on_close(5)` → −1; `on_open(6)` true.
- `test_web_ctl_frames_from_others_ignored`: slot 5; `send(6, "L 1")` and
  `send(6, "x")` → `unknown_count() == 0`, `bad_count() == 0`.
- `test_web_ctl_counts_unknown_and_bad`: slot 5; `send(5, "L 1")`, `send(5, "D 1")` → 1 and 1.
- `test_web_ctl_callbacks_quiet`: `on_open(5, 0)`, `send(5, "D 300 0 0 0", 0)`,
  `on_close(5)` → `log_len() == 0` and `uart_tx_len() == 0`.
- `test_web_ctl_callbacks_use_critical_section`: after `on_open` and `send`,
  `critical_enter_count()` grew by at least 2 and `critical_depth() == 0`.
- `test_web_ctl_drive_forwarded`: `bring_link_up()` at t = 0,
  `take_tx_frames` to clear; `on_open(5, 0)`, `send(5, "D 300 0 -100 0", 5)`,
  `web_ctl_poll(10)`, `link_mgr_poll()` at t = 10 → last DRIVE {300, 0, −100, 0}.
- `test_web_ctl_drive_zero_when_link_down`: no `bring_link_up`;
  `link_mgr_set_drive(100, 0, 0, 0)`; `on_open(5, 0)`, `send(5, "D 300 0 0 0", 0)`,
  `web_ctl_poll(0)`, `link_mgr_poll()` at t = 0 → last DRIVE all zeros.
- `test_web_ctl_stop_command`: `on_open(5, 0)`, `send(5, "S", 0)`,
  `web_ctl_poll(0)` → `take_tx_frames(PROTOCOL_CMD_STOP, nullptr) == 1`.
- `test_web_ctl_timeout_stops_once`: `on_open(5, 0)`, `send(5, "D 0 0 0 0", 0)`,
  `web_ctl_poll(0)`, clear TX; `web_ctl_poll(299)` → 0 STOP; `web_ctl_poll(300)`
  → 1 STOP and the log contains `web: control timeout\n`; `web_ctl_poll(400)` → 0 STOP.
- `test_web_ctl_commands_keep_alive`: `on_open(5, 0)`; for t = 0 to 1000 in
  steps of 10: when `t % 50 == 0`, `send(5, "D 0 0 0 0", t)`; `web_ctl_poll(t)`;
  take TX → 0 STOP frames in total.
- `test_web_ctl_close_stops`: `on_open(5, 0)`, `web_ctl_poll(0)`, clear TX
  and log; `on_close(5)`, `web_ctl_poll(10)` → 1 STOP, log exactly
  `"web: controller disconnected\n"`.
- `test_web_ctl_logs_events`: `on_open(5, 0)`, `on_open(6, 0)`,
  `web_ctl_poll(0)` → log exactly `"web: controller connected\nweb: client refused\n"`.
- `test_web_ctl_late_frame_no_timeout`: `on_open(5, 0)`,
  `send(5, "D 0 0 0 0", 105)`, `web_ctl_poll(100)` → 0 STOP and no
  `web: control timeout` in the log.
- `test_net_mock_ws_defaults`: `web_server_idf_send_text(3, "hi", 2)` true,
  `ws_send_calls() == 1`, `last_ws_fd() == 3`, `last_ws_text() == "hi"`.
- `test_web_server_pushes_status_to_controller`: `link_mgr_init()`,
  `web_server_init()` at t = 0, `web_ctl_on_open(7, 0)`;
  `web_server_poll()` at t = 499 → `ws_send_calls() == 0`; at t = 500 → 1,
  `last_ws_fd() == 7`, `last_ws_text()` contains `"ctl":true`.
- `test_web_server_no_push_without_controller`: init at t = 0, poll at t = 500 → 0 calls.
- `test_web_server_poll_runs_control`: init at t = 0, `web_ctl_on_open(7, 0)`,
  `web_ctl_on_close(7)`, `web_server_poll()` at t = 10 → the log contains
  `web: controller disconnected\n` and one STOP frame was written to the UART.

## Risks / Trade-offs

- [A command is applied up to one loop pass (10 ms) after it arrives] →
  fine against a 50 ms send period.
- [Only the latest command per pass is kept] → intended: joystick commands
  supersede each other. A `S` followed by a `D` in the same pass drives.
  (planner decision)
- [The refused client gets no status] → intended for 004: one phone at a time.
- [`malloc` per status push, twice a second] → negligible on the XIAO.

## Open Questions

None.
