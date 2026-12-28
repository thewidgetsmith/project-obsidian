# Design

## Context

Requires `add-captive-portal` (archived first). From it and earlier changes:
the adapter pattern and network mock (`test/test_mock_net.h`, namespace
`mock_net`); `CONFIG_WEB_HTTP_PORT` (80); `app.cpp`, whose `app_init()` ends
with the `captive_dns` block. ESP-IDF 6.1 with PlatformIO
`espressif32@8.0.0`: PlatformIO runs the ESP-IDF component manager when
`firmware/xiao/src/idf_component.yml` exists, downloads components into
`firmware/xiao/managed_components/` and writes `firmware/xiao/dependencies.lock`.
The user approved `espressif/mdns` while planning roadmap 004: adding it in
this change is not a reason to stop under the apply guidance's
"new third-party dependency" rule. Any other new dependency still is. Layout
rules: `docs/reference/layout-xiao.md`.

Part 5 of 5 of roadmap 004.

## Goals / Non-Goals

**Goals:**
- `obsidian.local` and an `_http._tcp` announcement, with the dependency
  pinned by a committed lock file.

**Non-Goals:**
- Any other component or service record.
- Tasks of our own: the mDNS component runs its own task, which this design
  allows.

## Decisions

### D1. Configuration — `firmware/xiao/include/config.h`

New section `// ─── mDNS ───` after "Captive portal":

```cpp
#define CONFIG_MDNS_HOSTNAME "obsidian"        ///< Answers to obsidian.local
#define CONFIG_MDNS_INSTANCE "Obsidian rover"  ///< Instance name of the HTTP service
```

### D2. Adapter API and fake — `firmware/xiao/include/mdns_svc_idf.h`

```cpp
bool mdns_svc_idf_start(const char* hostname, const char* instance, uint16_t http_port);  // false on error
```

Fake (`test/test_mock_net.cpp` / `.h`, namespace `mock_net`):

```cpp
void        set_mdns_start_ok(bool ok);  // default true
uint16_t    mdns_start_calls();
const char* last_mdns_hostname();        // "" before the first call
const char* last_mdns_instance();        // ""
uint16_t    last_mdns_port();            // 0
```

### D3. Module — `firmware/xiao/include/mdns_svc.h`, `src/mdns_svc.cpp`

```cpp
bool mdns_svc_init();
```

If `!mdns_svc_idf_start(CONFIG_MDNS_HOSTNAME, CONFIG_MDNS_INSTANCE, CONFIG_WEB_HTTP_PORT)`,
log `mdns: start failed` and return false. Otherwise log `mdns: ` +
`CONFIG_MDNS_HOSTNAME` + `.local` and return true. There is no poll function.
Append `+<mdns_svc.cpp>` to `build_src_filter`.

### D4. Dependency — `firmware/xiao/src/idf_component.yml`, `dependencies.lock`, `.gitignore`

`firmware/xiao/src/idf_component.yml`, exactly:

```yaml
dependencies:
  espressif/mdns: "^1.16.0"
```

The first `tools/run-checks.sh xiao` build resolves it and writes
`firmware/xiao/dependencies.lock`; commit that file. Add
`managed_components/` under the "ESP-IDF build artifacts" block of the
repo-root `.gitignore`. If the build reports that no `espressif/mdns`
version supports this ESP-IDF, stop and report the build's message: choosing
another version range is a decision for the human.

`docs/reference/toolchain.md` gets a short "Managed components" section: the
XIAO uses ESP-IDF's component manager for `espressif/mdns` only (approved for
roadmap 004); `src/idf_component.yml` lists it; `dependencies.lock` pins it
and is committed; `managed_components/` is downloaded on the first build
(network needed once) and ignored by git; adding a component needs the
user's approval.

### D5. Adapter — `firmware/xiao/src/mdns_svc_idf.cpp`

Whole body inside `#ifdef ESP_PLATFORM`. Includes `"mdns_svc_idf.h"`,
`"mdns.h"`. `mdns_svc_idf_start`: `mdns_init()`,
`mdns_hostname_set(hostname)`, `mdns_instance_name_set(instance)`,
`mdns_service_add(instance, "_http", "_tcp", http_port, nullptr, 0)`; false
as soon as one does not return `ESP_OK`. If the resolved component version
names these differently, ask `researcher` for that version's equivalents.

### D6. App wiring — `firmware/xiao/src/app.cpp`

After the `captive_dns` block in `app_init()`: `mdns_svc_init()`, then
`mdns_svc: ` + `OK`/`FAIL`, counting a failure. `app_loop_once()` is
unchanged. `test_app_init_logs_in_order` expects exactly:

```
"XIAO firmware starting\n"
"wifi: AP obsidian-A1B2 channel 6\n"
"wifi_mgr: OK\n"
"link_mgr: OK\n"
"web: http server on port 80\n"
"web_server: OK\n"
"dns: captive portal on 192.168.4.1\n"
"captive_dns: OK\n"
"mdns: obsidian.local\n"
"mdns_svc: OK\n"
"XIAO firmware initialized \xE2\x80\x94 all subsystems ready\n"
```

### D7. Tests (Unity, env `test_xiao_esp32s3`)

Every test is registered with `RUN_TEST` in `test/test_main.cpp`.

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test/test_net_mock.cpp` | `test_net_mock_mdns_defaults` |
| 1.2 | `test/test_mdns_svc.cpp` | `test_mdns_svc_init_starts`, `test_mdns_svc_init_fail` |

Notes:
- `test_net_mock_mdns_defaults`: `mdns_svc_idf_start("h", "i", 8080)` true,
  `mdns_start_calls() == 1`, last values `"h"`, `"i"`, 8080.
- `test_mdns_svc_init_starts`: true; one start with `"obsidian"`,
  `"Obsidian rover"`, 80; log exactly `"mdns: obsidian.local\n"`.
- `test_mdns_svc_init_fail`: `set_mdns_start_ok(false)` → false; log exactly
  `"mdns: start failed\n"`.

## Risks / Trade-offs

- [The first board build needs network access to fetch the component] →
  documented in `docs/reference/toolchain.md`; later builds use
  `managed_components/`, and the lock file keeps the version fixed.
- [A component update could change behavior] → the lock file pins it;
  updating is a deliberate change.
- [mDNS and the captive DNS both run] → no conflict: mDNS uses UDP 5353
  multicast, the captive DNS uses UDP 53.

## Open Questions

None.
