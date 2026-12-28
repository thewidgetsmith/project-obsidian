# Design

## Context

Requires `add-xiao-foundation` and `add-xiao-link-manager` (both archived).
From them: the HAL (`hal::now_ms`, `hal::log_write`), the HAL mock
(`obsidian::hal::mock::reset`, `set_now_ms`, `log_data`, `log_len`,
`log_clear`), `utils::log_print`, `utils::log_println`, `utils::format_u32`,
and `app.cpp`, whose `app_init()` already logs `wifi_mgr: OK|FAIL` after
`wifi_mgr_init()` and whose `app_loop_once()` already calls `wifi_mgr_poll()`.
Neither `app.cpp` nor `main.cpp` changes. The ESP-IDF in use is 6.1
(PlatformIO `espressif32@8.0.0`); Wi-Fi, NVS and netif are part of it.

Layout rules: `docs/reference/layout-xiao.md`. ESP-IDF headers are allowed
only in `src/<module>_idf.cpp` adapters, inside `#ifdef ESP_PLATFORM`; adapters
are never in `build_src_filter`.

This is part 1 of 5 of roadmap 004. The later parts are `add-web-server`,
`add-web-control`, `add-captive-portal` and `add-mdns`; they extend the
network mock introduced here.

## Goals / Non-Goals

**Goals:**
- A joinable WPA2 AP named from the MAC, with all naming and logging logic
  host-tested.
- One adapter pattern every later network change copies: a host-safe
  `include/<module>_idf.h`, the ESP-IDF code in `src/<module>_idf.cpp`, and a
  host fake in `test/test_mock_net.cpp`.

**Non-Goals:**
- Station mode, internet access, provisioning, or a changeable password.
- New FreeRTOS tasks or timers of our own. The Wi-Fi driver's internal tasks
  are allowed (they are part of ESP-IDF's Wi-Fi stack).
- Wi-Fi event handlers: the station count is polled instead (planner decision),
  so no code runs on the event task.

## Decisions

### D1. Adapter API — `firmware/xiao/include/wifi_mgr_idf.h`

Host-safe header (only `<stddef.h>`, `<stdint.h>`, `<stdbool.h>`), global
namespace, Doxygen on each declaration:

```cpp
bool wifi_mgr_idf_read_mac(uint8_t mac[6]);   // soft-AP MAC; false on error
bool wifi_mgr_idf_start_ap(const char* ssid, const char* password,
                           uint8_t channel, uint8_t max_sta);  // false on any error
int  wifi_mgr_idf_station_count();            // joined stations, or -1 on error
```

### D2. Adapter — `firmware/xiao/src/wifi_mgr_idf.cpp`

The whole file body is inside `#ifdef ESP_PLATFORM` … `#endif`. Includes:
`"wifi_mgr_idf.h"`, `<string.h>`, `"esp_mac.h"`, `"esp_wifi.h"`,
`"esp_netif.h"`, `"esp_event.h"`, `"nvs_flash.h"`.

- `wifi_mgr_idf_read_mac`: `esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP) == ESP_OK`.
- `wifi_mgr_idf_start_ap`, in this order, returning false as soon as a call
  does not return `ESP_OK`:
  1. `nvs_flash_init()`; if it returns `ESP_ERR_NVS_NO_FREE_PAGES` or
     `ESP_ERR_NVS_NEW_VERSION_FOUND`, call `nvs_flash_erase()` and then
     `nvs_flash_init()` again.
  2. `esp_netif_init()`, `esp_event_loop_create_default()`, then
     `esp_netif_create_default_wifi_ap()` (false if it returns `nullptr`).
  3. `wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT(); esp_wifi_init(&cfg)`.
  4. A zeroed `wifi_config_t wc`: copy `ssid` into `wc.ap.ssid` and
     `password` into `wc.ap.password` with `strncpy` (sizes from the struct),
     `wc.ap.ssid_len = strlen(ssid)`, `wc.ap.channel = channel`,
     `wc.ap.max_connection = max_sta`, `wc.ap.authmode = WIFI_AUTH_WPA2_PSK`,
     `wc.ap.pmf_cfg.required = false`.
  5. `esp_wifi_set_mode(WIFI_MODE_AP)`, `esp_wifi_set_config(WIFI_IF_AP, &wc)`,
     `esp_wifi_start()`, `esp_wifi_set_ps(WIFI_PS_NONE)`.
- `wifi_mgr_idf_station_count`: `wifi_sta_list_t list = {};`
  `esp_wifi_ap_get_sta_list(&list) == ESP_OK ? list.num : -1`.

The adapter never logs (the module does). If an ESP-IDF 6.1 name above does
not exist, ask `researcher` for the 6.1 equivalent; don't guess.

### D3. Configuration — `firmware/xiao/include/config.h`

New section `// ─── Wi-Fi access point ───` after "Link manager":

```cpp
#define CONFIG_WIFI_AP_SSID_PREFIX "obsidian-" ///< SSID prefix; 4 MAC hex digits follow
#define CONFIG_WIFI_AP_PASSWORD "0b51d1a0"     ///< WPA2 password (committed on purpose: toy, no internet)
#define CONFIG_WIFI_AP_CHANNEL 6               ///< 2.4 GHz channel
#define CONFIG_WIFI_AP_MAX_STA 4               ///< Maximum joined stations
#define CONFIG_WIFI_STA_POLL_MS 1000           ///< Station-count poll period
```

### D4. Module — `firmware/xiao/include/wifi_mgr.h`, `src/wifi_mgr.cpp`

Replaces the stub (keep the file names; remove both `TODO(add-wifi-server)`
markers and the "stub" wording):

```cpp
size_t wifi_mgr_format_ssid(const uint8_t mac[6], char* buf, size_t len);
bool   wifi_mgr_init();
void   wifi_mgr_poll();
```

`wifi_mgr.h` includes `<stddef.h>` and `<stdint.h>`.

- `wifi_mgr_format_ssid`: writes `CONFIG_WIFI_AP_SSID_PREFIX` then
  `mac[4]` and `mac[5]` as two uppercase hex digits each (from the table
  `"0123456789ABCDEF"`), then NUL. Returns the length without the NUL. If
  `strlen(prefix) + 4 + 1 > len` it returns 0 and, when `len > 0`, sets
  `buf[0] = '\0'`.
- `wifi_mgr.cpp` holds
  `static_assert(sizeof(CONFIG_WIFI_AP_PASSWORD) - 1 >= 8 && sizeof(CONFIG_WIFI_AP_PASSWORD) - 1 <= 63, "WPA2 password must be 8-63 characters");`
- File-static state, reset by `wifi_mgr_init()`: `bool g_started = false`,
  `int g_last_sta_count = 0`, `uint32_t g_last_sta_poll_ms = 0`,
  `char g_ssid[33]`.
- `wifi_mgr_init()`:
  1. Reset the state. `uint8_t mac[6]`; if `!wifi_mgr_idf_read_mac(mac)`, log
     `wifi: AP start failed` and return false.
  2. `wifi_mgr_format_ssid(mac, g_ssid, sizeof(g_ssid))`.
  3. If `!wifi_mgr_idf_start_ap(g_ssid, CONFIG_WIFI_AP_PASSWORD, CONFIG_WIFI_AP_CHANNEL, CONFIG_WIFI_AP_MAX_STA)`,
     log `wifi: AP start failed` and return false.
  4. Log one line, `wifi: AP ` + `g_ssid` + ` channel ` + the channel
     (`utils::format_u32`): `utils::log_print` for the parts, then
     `utils::log_println` for the last part. Example: `wifi: AP obsidian-A1B2 channel 6`.
  5. `g_started = true`, `g_last_sta_poll_ms = hal::now_ms()`, return true.
- `wifi_mgr_poll()`: if `!g_started`, return. With `now = hal::now_ms()`, if
  `now - g_last_sta_poll_ms >= CONFIG_WIFI_STA_POLL_MS`: set
  `g_last_sta_poll_ms = now`, `n = wifi_mgr_idf_station_count()`; if `n >= 0`
  and `n != g_last_sta_count`, log `wifi: stations <n>` and store `n`.

### D5. Network mock — `firmware/xiao/test/test_mock_net.h`, `test_mock_net.cpp`

Host fake of every `*_idf.h` API, extended by later changes. Namespace
`mock_net` for the controls; the faked functions keep their global names.

```cpp
namespace mock_net {
void        reset();                          // restores every default below
void        set_mac(const uint8_t mac[6]);    // default 34:85:18:00:A1:B2
void        set_read_mac_ok(bool ok);         // default true
void        set_start_ap_ok(bool ok);         // default true
uint16_t    start_ap_calls();                 // calls since reset
const char* last_ssid();                      // "" before the first call
const char* last_password();                  // ""
uint8_t     last_channel();                   // 0
uint8_t     last_max_sta();                   // 0
void        set_station_count(int n);         // default 0; returned by wifi_mgr_idf_station_count()
uint16_t    station_count_calls();            // calls since reset
}  // namespace mock_net
```

`wifi_mgr_idf_start_ap` copies `ssid` and `password` into 33- and 65-byte
static buffers and records channel and stations even when it is set to
fail. `setUp()` in `test/test_main.cpp` calls `mock_net::reset()` after
`obsidian::hal::mock::reset()`.

### D6. Layout page — `docs/reference/layout-xiao.md`

- "Placement Rules", ESP-IDF bullet: add that an adapter's API is declared in
  a host-safe `include/<module>_idf.h`, so the module can call it and host
  tests can fake it.
- "Mocks" bullet: becomes "Mocks live in `test/test_mock_*.cpp`. They replace
  real implementations at link time: the HAL in `test_mock_hal.cpp`, every
  `*_idf.h` adapter in `test_mock_net.cpp`. The mocks' own tests live in
  `test_net_mock.cpp`, because the rules check skips `test_mock_*` files."
- "Adding a Module" table: add the row `include/foo_idf.h` — "Only with
  `src/foo_idf.cpp`: the adapter's host-safe API; faked in
  `test/test_mock_net.cpp`".

### D7. Tests (Unity, env `test_xiao_esp32s3`)

Every test is registered with `RUN_TEST` in `test/test_main.cpp`. Tests that
read the log call `obsidian::hal::mock::log_clear()` first, or compare
against the whole log after `setUp()`.

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test/test_net_mock.cpp` | `test_net_mock_defaults` |
| 1.2 | `test/test_wifi_mgr.cpp` | `test_wifi_mgr_format_ssid`, `test_wifi_mgr_format_ssid_exact_buffer`, `test_wifi_mgr_format_ssid_short_buffer` |
| 1.3 | `test/test_wifi_mgr.cpp` | `test_wifi_mgr_init_starts_ap`, `test_wifi_mgr_init_mac_fail`, `test_wifi_mgr_init_start_fail`, `test_wifi_mgr_poll_logs_station_changes`, `test_wifi_mgr_poll_once_per_second`, `test_wifi_mgr_poll_after_failed_init_idle` |

Notes:
- `test_net_mock_defaults`: after `mock_net::reset()`, `wifi_mgr_idf_read_mac`
  returns true with `34 85 18 00 A1 B2`, `wifi_mgr_idf_start_ap("a", "b", 1, 2)`
  returns true and `start_ap_calls() == 1`, `wifi_mgr_idf_station_count() == 0`.
  (The mock's own tests live in `test/test_net_mock.cpp`: `tools/check-conventions.py`
  does not look for test definitions in `test_mock_*.cpp` files.)
- `test_wifi_mgr_format_ssid`: MAC `34:85:18:00:A1:B2`, 33-byte buffer →
  returns 13, `"obsidian-A1B2"`.
- `test_wifi_mgr_format_ssid_exact_buffer`: 14-byte buffer → 13, `"obsidian-A1B2"`.
- `test_wifi_mgr_format_ssid_short_buffer`: 13-byte buffer → 0, `""`.
- `test_wifi_mgr_init_starts_ap`: `wifi_mgr_init()` true; `start_ap_calls() == 1`,
  `last_ssid() == "obsidian-A1B2"`, `last_password() == "0b51d1a0"`,
  `last_channel() == 6`, `last_max_sta() == 4`; the log is exactly
  `"wifi: AP obsidian-A1B2 channel 6\n"`.
- `test_wifi_mgr_init_mac_fail`: `set_read_mac_ok(false)` → false,
  `start_ap_calls() == 0`, log `"wifi: AP start failed\n"`.
- `test_wifi_mgr_init_start_fail`: `set_start_ap_ok(false)` → false, log
  `"wifi: AP start failed\n"`.
- `test_wifi_mgr_poll_logs_station_changes`: init at t = 0, `log_clear()`;
  station count 1, poll at t = 1000; count 0, poll at t = 2000; poll at
  t = 3000 → the log is exactly `"wifi: stations 1\nwifi: stations 0\n"`.
- `test_wifi_mgr_poll_once_per_second`: init at t = 0, count 1, poll at
  t = 999 → `station_count_calls() == 0` and the log is unchanged.
- `test_wifi_mgr_poll_after_failed_init_idle`: `set_start_ap_ok(false)`, init,
  poll at t = 5000 → `station_count_calls() == 0`.

Task 1.3 also deletes `test/test_stubs.cpp` (its only test,
`test_stubs_wifi_mgr_init`, is replaced) and its declaration and `RUN_TEST`
line in `test/test_main.cpp`, and changes `test_app_init_logs_in_order` in
`test/test_app.cpp` to expect exactly:

```
"XIAO firmware starting\n"
"wifi: AP obsidian-A1B2 channel 6\n"
"wifi_mgr: OK\n"
"link_mgr: OK\n"
"XIAO firmware initialized \xE2\x80\x94 all subsystems ready\n"
```

## Risks / Trade-offs

- [The password is in the repo] → accepted by the user: a toy on its own
  network with no internet. A stronger scheme would be its own change.
- [Station count is polled once a second] → a join or leave shows up in the
  log up to 1 s late; nothing depends on it.
- [`esp_wifi_init` and friends allocate from the heap] → fine on the XIAO
  (8 MB PSRAM); the no-heap rule applies to the ATmega only.

## Open Questions

None.
