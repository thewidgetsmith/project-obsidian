# Design

## Context

Requires `add-wifi-ap` (archived first). From it and earlier changes: the
adapter pattern (`include/<module>_idf.h`, `src/<module>_idf.cpp`, fakes in
`test/test_mock_net.cpp`, controls in namespace `mock_net`, reset in
`setUp()`); `wifi_mgr`; `link_mgr` (file-static state named `g_*`: `g_up`,
`g_mismatch`, `g_rx_seen`, `g_last_rx_ms`; `process_received_frames()`
handles `HELLO_ACK`); the HAL and its mock (`obsidian::hal::mock::reset`,
`set_now_ms`, `uart_inject_rx`, `log_data`, `log_len`, `log_clear`);
`protocol_build_frame` and `protocol_encode_telemetry` from
`firmware/shared/protocol.h`; `app.cpp`. ESP-IDF 6.1; `esp_http_server` is
part of it. Layout rules: `docs/reference/layout-xiao.md`.

Part 2 of 5 of roadmap 004. `add-web-control` adds the WebSocket to this
server; `add-captive-portal` adds the redirects.

## Goals / Non-Goals

**Goals:**
- The status JSON and its error codes fully host-tested, byte for byte.
- The HTTP server's task never touches `link_mgr`: it reads a snapshot that
  the main loop publishes.

**Non-Goals:**
- New FreeRTOS tasks or timers of our own. `esp_http_server` runs its own
  task; that is allowed by this design.
- A filesystem partition or gzip for the page (roadmap 005 decides).
- Operator-facing wording: `err_detail` is technical; roadmap 005 turns `err`
  into friendly text.

## Decisions

### D1. HAL critical section — `firmware/xiao/include/hal/hal.h`, `src/hal/hal.cpp`

New section `// ─── Critical section ───` in `hal.h`, in `obsidian::hal`:

```cpp
void critical_enter();  // enter the shared critical section (any task)
void critical_exit();   // leave it; one exit per enter
```

`hal.cpp`: `static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;`,
`critical_enter()` is `taskENTER_CRITICAL(&s_mux);`, `critical_exit()` is
`taskEXIT_CRITICAL(&s_mux);` (`freertos/FreeRTOS.h` is already included).
Holders copy plain data only: no logging, no waiting, no calls into other
modules or ESP-IDF.

Mock (`test/test_mock_hal.h` / `.cpp`, namespace `obsidian::hal::mock`):

```cpp
uint16_t critical_depth();        // current nesting depth
uint32_t critical_enter_count();  // critical_enter() calls since reset()
```

`critical_enter()` increments both; `critical_exit()` decrements the depth
(never below 0); `reset()` zeroes both.

### D2. Link state — `firmware/xiao/include/link_mgr.h`, `src/link_mgr.cpp`

Add to `link_mgr.h` (section `// ─── Types ───` and `// ─── Public API ───`):

```cpp
enum link_reason_t : uint8_t {
    LINK_REASON_NONE = 0,              ///< Link up
    LINK_REASON_NO_REPLY = 1,          ///< No uplink frame within CONFIG_LINK_WATCHDOG_MS
    LINK_REASON_VERSION_MISMATCH = 2,  ///< Last HELLO_ACK reported VERSION_MISMATCH
};

struct link_state_t {
    bool up;                   ///< link_mgr_is_up()
    link_reason_t reason;      ///< Why the link is down, NONE while up
    bool ever_rx;              ///< An uplink frame arrived since link_mgr_init()
    uint32_t ms_since_uplink;  ///< hal::now_ms() - last uplink frame, 0 if none
    uint8_t peer_version;      ///< Version byte of the last HELLO_ACK, 0 if none
};

void link_mgr_get_state(link_state_t* out);  // main loop only
```

`link_mgr.cpp`: new file-static `uint8_t g_peer_version = 0`, reset by
`link_mgr_init()`. In `process_received_frames()`, for every `HELLO_ACK` with
`frame.len == PROTOCOL_LEN_HELLO_ACK`, set `g_peer_version = frame.payload[0]`
before the status check. `link_mgr_get_state`: `up = g_up`;
`reason = g_up ? LINK_REASON_NONE : (g_mismatch ? LINK_REASON_VERSION_MISMATCH : LINK_REASON_NO_REPLY)`;
`ever_rx = g_rx_seen`; `ms_since_uplink = g_rx_seen ? hal::now_ms() - g_last_rx_ms : 0`;
`peer_version = g_peer_version`. It does not poll.

### D3. Status formatter — `firmware/xiao/include/web_status.h`, `src/web_status.cpp`

```cpp
#include "link_mgr.h"   // link_reason_t

struct web_status_t {
    bool link;
    bool have_battery;
    uint16_t voltage_mv;
    int16_t current_ma;
    uint8_t flags;
    bool ctl;
    link_reason_t reason;
    bool ever_rx;
    uint32_t silent_ms;
    uint8_t peer_version;
};

size_t web_status_format(const web_status_t* s, char* buf, size_t len);
```

`web_status_format` uses `snprintf` with exactly this format (no spaces):

```
{"v":%d,"link":%s,"mv":%s,"ma":%s,"flags":%s,"ctl":%s,"err":"%s","err_detail":"%s"}
```

- `v`: `CONFIG_WEB_API_VERSION`. `link`, `ctl`: `true`/`false`.
- `mv`, `ma`, `flags`: when `have_battery`, the decimal values (format each
  into an 8-byte buffer first: `%u` with an `unsigned` cast, `%d` with an
  `int` cast, `%u`); otherwise the text `null`.
- `err` / `err_detail` by `reason`:
  - `LINK_REASON_NONE`: `""` / `""`.
  - `LINK_REASON_NO_REPLY`: `link_down` / `motor controller silent for <silent_ms> ms`
    when `ever_rx`, else `no reply from motor controller since boot`.
  - `LINK_REASON_VERSION_MISMATCH`: `link_version` /
    `motor controller protocol v<peer_version>, XIAO v<PROTOCOL_VERSION>`.
  The detail is formatted into a 64-byte buffer first (`%lu` with an
  `unsigned long` cast for `silent_ms`).
- If `snprintf` returns a negative value or one `>= len`: set `buf[0] = '\0'`
  when `len > 0` and return 0. Otherwise return the length.

No string in the JSON comes from outside the firmware, so no escaping is
needed. New config, section `// ─── Web server ───` in
`firmware/xiao/include/config.h`:

```cpp
#define CONFIG_WEB_API_VERSION 1        ///< "v" in the status JSON
#define CONFIG_WEB_STATUS_BUF_SIZE 192  ///< Bytes for one status JSON
```

Append `+<web_status.cpp>` to `build_src_filter`.

### D4. Adapter API — `firmware/xiao/include/web_server_idf.h`, and its fake

```cpp
bool web_server_idf_start(uint16_t port);  // starts esp_http_server and registers the handlers; false on error
```

Fake in `test/test_mock_net.cpp`, controls in `test/test_mock_net.h`:

```cpp
namespace mock_net {
void     set_web_start_ok(bool ok);  // default true
uint16_t web_start_calls();          // since reset
uint16_t last_web_port();            // 0 before the first call
}
```

Config (same section as D3):

```cpp
#define CONFIG_WEB_HTTP_PORT 80      ///< HTTP server port
#define CONFIG_WEB_SNAPSHOT_MS 100   ///< Status snapshot refresh period
```

### D5. Module — `firmware/xiao/include/web_server.h`, `src/web_server.cpp`

```cpp
bool   web_server_init();
void   web_server_poll();                                    // main loop only
size_t web_server_status_json(bool ctl, char* buf, size_t len);  // any task
```

File-static state: `web_status_t g_snapshot` (guarded by the HAL critical
section), `uint32_t g_last_snapshot_ms`, `bool g_started`.

- `publish_snapshot()` (file-static): fill a local `web_status_t` from
  `link_mgr_get_state()` (`link = up`, `reason`, `ever_rx`,
  `silent_ms = ms_since_uplink`, `peer_version`) and `link_mgr_get_battery()`
  (`have_battery` is its return value; copy `voltage_mv`, `current_ma`,
  `flags` when true), `ctl = false`; then `hal::critical_enter()`,
  `g_snapshot = local`, `hal::critical_exit()`.
- `web_server_init()`: `g_started = false`, `publish_snapshot()`,
  `g_last_snapshot_ms = hal::now_ms()`. If
  `!web_server_idf_start(CONFIG_WEB_HTTP_PORT)`: log `web: http server failed`,
  return false. Log `web: http server on port 80` (the port through
  `utils::format_u32`), `g_started = true`, return true.
- `web_server_poll()`: if `!g_started` return. If
  `hal::now_ms() - g_last_snapshot_ms >= CONFIG_WEB_SNAPSHOT_MS`: publish and
  store the time.
- `web_server_status_json(ctl, buf, len)`: `critical_enter()`, copy
  `g_snapshot` to a local, `critical_exit()`, set the local's `ctl`, return
  `web_status_format(&local, buf, len)`.

Append `+<web_server.cpp>` to `build_src_filter`.

### D6. Adapter — `firmware/xiao/src/web_server_idf.cpp`

Whole body inside `#ifdef ESP_PLATFORM`. Includes `"web_server_idf.h"`,
`"web_server.h"`, `"config.h"`, `"esp_http_server.h"`. File-static
`httpd_handle_t s_server = nullptr` (the next change adds handlers to it).

- Embedded page symbols:
  `extern const char index_html_start[] asm("_binary_index_html_start");`
  `extern const char index_html_end[] asm("_binary_index_html_end");`
  `EMBED_TXTFILES` adds a trailing NUL, so the length is
  `index_html_end - index_html_start - 1`.
- `GET /` handler: `httpd_resp_set_type(req, "text/html")`, send the page.
- `GET /status` handler: `char buf[CONFIG_WEB_STATUS_BUF_SIZE]`;
  `n = web_server_status_json(false, buf, sizeof(buf))`; if 0,
  `httpd_resp_send_500(req)`; else `httpd_resp_set_type(req, "application/json")`,
  `httpd_resp_set_hdr(req, "Cache-Control", "no-store")`,
  `httpd_resp_send(req, buf, n)`.
- `web_server_idf_start(port)`: `httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();`
  `cfg.server_port = port; cfg.lru_purge_enable = true; cfg.max_uri_handlers = 8;`
  `httpd_start(&s_server, &cfg) == ESP_OK`, then register both handlers
  (`httpd_register_uri_handler`); false if any call fails.

`firmware/xiao/src/CMakeLists.txt`: the `idf_component_register` call gets
`EMBED_TXTFILES ../web/index.html`.

### D7. Placeholder page — `firmware/xiao/web/index.html`

Exactly:

```html
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Obsidian rover</title>
<style>body{font-family:sans-serif;margin:1rem;background:#111;color:#eee}pre{white-space:pre-wrap}</style>
</head>
<body>
<h1>Obsidian rover</h1>
<p>The web UI arrives with roadmap 005. Live status:</p>
<pre id="status">loading…</pre>
<script>
async function refresh() {
  try {
    const r = await fetch('/status', { cache: 'no-store' });
    document.getElementById('status').textContent = JSON.stringify(await r.json(), null, 2);
  } catch (e) {
    document.getElementById('status').textContent = 'status unavailable: ' + e;
  }
}
refresh();
setInterval(refresh, 1000);
</script>
</body>
</html>
```

### D8. App wiring — `firmware/xiao/src/app.cpp`

In `app_init()`, after the `link_mgr` block, the same pattern:
`web_server_init()`, then `web_server: ` + `OK`/`FAIL`, counting a failure.
`app_loop_once()` becomes `wifi_mgr_poll(); web_server_poll(); link_mgr_poll();`
(the drive set by later web code goes out on the same pass).
`test_app_init_logs_in_order` in `test/test_app.cpp` expects exactly:

```
"XIAO firmware starting\n"
"wifi: AP obsidian-A1B2 channel 6\n"
"wifi_mgr: OK\n"
"link_mgr: OK\n"
"web: http server on port 80\n"
"web_server: OK\n"
"XIAO firmware initialized \xE2\x80\x94 all subsystems ready\n"
```

### D9. Layout page — `docs/reference/layout-xiao.md`

In the Skeleton, add after `test/`:
`├── web/                   # Files embedded in the firmware (EMBED_TXTFILES in src/CMakeLists.txt)`.
In "Build Files", add a bullet: "**Embedded files:** files in `web/` are
listed under `EMBED_TXTFILES` in `src/CMakeLists.txt` and read through their
`_binary_<name>_start` / `_end` symbols in an `_idf.cpp` adapter."

### D10. Tests (Unity, env `test_xiao_esp32s3`)

Every test is registered with `RUN_TEST` in `test/test_main.cpp`.
`test_web_server.cpp` has a file-static helper
`static void inject_telemetry(uint16_t mv, int16_t ma, uint8_t flags)`: it
encodes the values with `protocol_encode_telemetry`, builds a
`PROTOCOL_CMD_TELEMETRY` frame with `protocol_build_frame` and passes it to
`obsidian::hal::mock::uart_inject_rx`. Tests call `link_mgr_init()` before
`web_server_init()`.

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test/test_hal.cpp` | `test_hal_critical_section_depth` |
| 1.2 | `test/test_link_mgr.cpp` | `test_link_mgr_state_no_reply_at_boot`, `test_link_mgr_state_up`, `test_link_mgr_state_silent_after_watchdog`, `test_link_mgr_state_version_mismatch` |
| 2.1 | `test/test_web_status.cpp` | `test_web_status_link_up`, `test_web_status_link_down_silent`, `test_web_status_link_down_since_boot`, `test_web_status_version_mismatch`, `test_web_status_ctl_true`, `test_web_status_short_buffer` |
| 3.1 | `test/test_net_mock.cpp` | `test_net_mock_web_defaults` |
| 3.2 | `test/test_web_server.cpp` | `test_web_server_init_starts_http`, `test_web_server_init_fail`, `test_web_server_status_before_link`, `test_web_server_snapshot_every_100ms`, `test_web_server_status_uses_critical_section`, `test_web_server_status_ctl_flag` |

Notes:
- `test_hal_critical_section_depth`: `critical_enter()` → depth 1, entry
  count 1; `critical_exit()` → depth 0, count still 1.
- `test_link_mgr_state_no_reply_at_boot`: init and poll at t = 0 →
  `{up false, NO_REPLY, ever_rx false, 0, 0}`.
- `test_link_mgr_state_up`: TELEMETRY polled at t = 0, `set_now_ms(100)`,
  read → `{true, NONE, true, 100}`.
- `test_link_mgr_state_silent_after_watchdog`: TELEMETRY polled at t = 0,
  poll at t = 1520 → `{false, NO_REPLY, true, 1520}`.
- `test_link_mgr_state_version_mismatch`: inject `HELLO_ACK {0x02, PROTOCOL_STATUS_VERSION_MISMATCH}`,
  poll → `{false, VERSION_MISMATCH}`, `peer_version == 2`.
- `test_web_status_link_up`: `{link true, battery 7412/350/0, NONE}` →
  `{"v":1,"link":true,"mv":7412,"ma":350,"flags":0,"ctl":false,"err":"","err_detail":""}`.
- `test_web_status_link_down_silent`: `{false, battery 7400/-20/1, NO_REPLY, ever_rx, 1520}` →
  `{"v":1,"link":false,"mv":7400,"ma":-20,"flags":1,"ctl":false,"err":"link_down","err_detail":"motor controller silent for 1520 ms"}`.
- `test_web_status_link_down_since_boot`: `{false, no battery, NO_REPLY, !ever_rx}` →
  `{"v":1,"link":false,"mv":null,"ma":null,"flags":null,"ctl":false,"err":"link_down","err_detail":"no reply from motor controller since boot"}`.
- `test_web_status_version_mismatch`: `{false, no battery, VERSION_MISMATCH, peer 2}` →
  `{"v":1,"link":false,"mv":null,"ma":null,"flags":null,"ctl":false,"err":"link_version","err_detail":"motor controller protocol v2, XIAO v1"}`.
- `test_web_status_ctl_true`: as `link_up` with `ctl` true → contains `"ctl":true`.
- `test_web_status_short_buffer`: 16-byte buffer → 0, `""`.
- `test_net_mock_web_defaults`: `web_server_idf_start(8080)` true,
  `web_start_calls() == 1`, `last_web_port() == 8080`.
- `test_web_server_init_starts_http`: true, one start on port 80, log exactly
  `"web: http server on port 80\n"`.
- `test_web_server_init_fail`: `set_web_start_ok(false)` → false, log exactly
  `"web: http server failed\n"`.
- `test_web_server_status_before_link`: init at t = 0 →
  `web_server_status_json(false, …)` equals the `link_down_since_boot` JSON above.
- `test_web_server_snapshot_every_100ms`: init at t = 0;
  `inject_telemetry(7412, 350, 0)`; `link_mgr_poll()` at t = 0;
  `web_server_poll()` at t = 99 → JSON has `"link":false`;
  `web_server_poll()` at t = 100 → JSON equals the `link_up` JSON above.
- `test_web_server_status_uses_critical_section`: after init, note
  `critical_enter_count()`, call `web_server_status_json` → count + 1, depth 0.
- `test_web_server_status_ctl_flag`: `web_server_status_json(true, …)` contains `"ctl":true`.

## Risks / Trade-offs

- [`/status` lags the link by up to 100 ms] → fine for a page that refreshes
  once a second; `add-web-control` pushes at 500 ms.
- [`taskENTER_CRITICAL` masks interrupts on the calling core] → held only to
  copy a ~24-byte struct, far below the interrupt-latency budget.
- [Unknown paths return 404 until `add-captive-portal`] → intended.

## Open Questions

None.
