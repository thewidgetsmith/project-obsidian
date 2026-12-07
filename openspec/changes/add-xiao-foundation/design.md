# Design

## Context

`firmware/xiao/` is empty. The structure rules are in
`docs/reference/layout-xiao.md`; pins in `docs/hardware/xiao-esp32s3-sense.md`
(table "Firmware Assignments"). Conventions (namespaces, Doxygen, include
guards, section rulers, test naming) are in `AGENTS.md`. Earlier attempts
showed three traps this design avoids: host tests that link no real code, a
UART mock that loops TX back into RX, and ESP-IDF overriding `-std`.

The HAL and mock match `add-atmega-foundation` where the boards overlap
(clock, link UART, `log_write` and the mock log capture), so the UART link
changes' tests read the same on both boards.

## Goals / Non-Goals

**Goals:**
- A tree that passes `tools/run-checks.sh xiao --all-files`.
- A HAL small enough to mock completely (time, log output, link UART), with
  the mock in its final split TX/RX form so the UART link changes need no
  mock rework.
- A fixed boundary for ESP-IDF code beyond the HAL (`_idf.cpp` adapters), so
  later features (Wi-Fi, HTTP server, camera, I2S) don't grow the HAL.
- Host tests that compile the real `utils`, `app` and stub modules, including
  the boot sequence.

**Non-Goals:**
- Wi-Fi, camera, audio, SD, the link protocol, web assets and their storage
  (no `data/` directory, no filesystem partition).
- GPIO in the HAL: nothing here or in the UART link changes uses a pin directly. The
  first feature that does adds it.
- Silencing the boot ROM banner on GPIO43 (needs a permanent eFuse burn).
- Linting code inside `#ifdef ESP_PLATFORM` (stock clang can't parse the
  Xtensa compile database; see `docs/reference/toolchain.md`).

## Decisions

### D1. Build files (planner decision: copy these exactly)

`firmware/xiao/platformio.ini`:

```ini
; Project Obsidian — XIAO ESP32-S3 Sense firmware (ESP-IDF)

; ─── Board build ───
[env:xiao_esp32s3]
platform = espressif32@8.0.0
board = seeed_xiao_esp32s3
framework = espidf
monitor_speed = 115200
board_build.partitions = partitions.csv
build_flags =
    -Wall
    -Wextra
    -Werror
    -I../shared

; ─── Host unit tests ───
[env:test_xiao_esp32s3]
platform = native@1.2.1
test_framework = unity
test_build_src = yes
build_flags =
    -std=gnu++17
    -Wall
    -Wextra
    -Wpedantic
    -Werror
    -DUNIT_TEST
    -Iinclude
    -I../shared
build_src_filter =
    -<*>
    +<utils/utils.cpp>
    +<wifi_mgr.cpp>
    +<uart_if.cpp>
    +<app.cpp>
```

The platform version must equal `ESPRESSIF32_VERSION` in
`tools/container/versions.env`. Never leave it unpinned. `hal/hal.cpp`,
`main.cpp` and every `*_idf.cpp` stay out of `build_src_filter`.

`firmware/xiao/CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.16.0)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(obsidian_xiao)
```

`firmware/xiao/src/CMakeLists.txt` (ESP-IDF ignores `-std` in `build_flags`):

```cmake
file(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.cpp)
idf_component_register(SRCS ${app_sources} INCLUDE_DIRS ../include ../../shared)
target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++17)
```

`firmware/xiao/sdkconfig.defaults`:

```
CONFIG_ESPTOOLPY_FLASHSIZE_8MB=y
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y
CONFIG_ESP_CONSOLE_SECONDARY_NONE=y
CONFIG_LOG_DEFAULT_LEVEL_INFO=y
CONFIG_FREERTOS_HZ=1000
CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH=y
CONFIG_ESP_COREDUMP_DATA_FORMAT_ELF=y
CONFIG_PARTITION_TABLE_CUSTOM=y
CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions.csv"
```

`CONFIG_ESP_CONSOLE_SECONDARY_NONE` keeps ESP-IDF from mirroring the console
onto UART0 (GPIO43/44, the link pins). `CONFIG_FREERTOS_HZ=1000` makes one
tick 1 ms, so `CONFIG_LOOP_PERIOD_MS` maps to whole ticks.

`firmware/xiao/partitions.csv`:

```
# Name,   Type, SubType,  Offset,   Size
nvs,      data, nvs,      0x9000,   0x6000
phy_init, data, phy,      0xf000,   0x1000
factory,  app,  factory,  0x10000,  6M
coredump, data, coredump, 0x610000, 64K
```

`firmware/xiao/.clang-tidy`: enable `clang-analyzer-*, bugprone-*,
cppcoreguidelines-*, misc-*, modernize-*, performance-*, portability-*,
readability-*, cert-*`; `WarningsAsErrors: '*'`; `HeaderFilterRegex: '.*'`;
`FormatStyle: file`. Disable: `readability-magic-numbers,
cppcoreguidelines-avoid-magic-numbers, modernize-macro-to-enum,
cppcoreguidelines-macro-to-enum, cppcoreguidelines-macro-usage,
modernize-use-trailing-return-type, readability-identifier-length,
readability-braces-around-statements, readability-implicit-bool-conversion,
cppcoreguidelines-avoid-non-const-global-variables,
bugprone-easily-swappable-parameters, misc-unused-parameters,
cppcoreguidelines-avoid-c-arrays, modernize-avoid-c-arrays,
cppcoreguidelines-pro-bounds-constant-array-index,
cppcoreguidelines-pro-bounds-array-to-pointer-decay,
cppcoreguidelines-pro-type-vararg, misc-include-cleaner,
misc-const-correctness, performance-enum-size,
modernize-concat-nested-namespaces`.

### D2. HAL interface — `firmware/xiao/include/hal/hal.h`

```cpp
namespace obsidian::hal {
uint32_t now_ms();                                        // ms since boot
void     delay_ms(uint32_t ms);                           // yields >= 1 tick; main.cpp only
void     log_write(const uint8_t* data, size_t len);      // USB console; blocking is fine
bool     uart_init(uint32_t baud);                        // link UART, CONFIG_UART_PORT
size_t   uart_write(const uint8_t* data, size_t len);     // bytes accepted; never waits
size_t   uart_read(uint8_t* buf, size_t len, uint32_t timeout_ms);  // 0 = never block
}  // namespace obsidian::hal
```

Each declaration gets a Doxygen block with `@param` / `@return`.

Real (`firmware/xiao/src/hal/hal.cpp`, every ESP-IDF include and use inside
`#ifdef ESP_PLATFORM`):
- `now_ms`: `static_cast<uint32_t>(esp_timer_get_time() / 1000)`.
- `delay_ms`: `TickType_t t = pdMS_TO_TICKS(ms); vTaskDelay(t > 0 ? t : 1);`
  — always yields at least one tick.
- `log_write`: `fwrite(data, 1, len, stdout); fflush(stdout);` (planner
  decision; stdout is the USB-Serial-JTAG console).
- `uart_init`: `uart_param_config` (8N1, no flow control, given baud) +
  `uart_set_pin(CONFIG_UART_PORT, CONFIG_UART_TX_PIN, CONFIG_UART_RX_PIN,
  UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE)` +
  `uart_driver_install(CONFIG_UART_PORT, CONFIG_UART_RX_BUF_SIZE,
  CONFIG_UART_TX_BUF_SIZE, 0, nullptr, 0)`.
- `uart_write`: `uart_get_tx_buffer_free_size(CONFIG_UART_PORT, &free)`, then
  `uart_write_bytes` with `min(len, free)` bytes; returns the count written.
  With a TX ring buffer that has room, `uart_write_bytes` copies and returns
  without waiting.
- `uart_read`: `uart_read_bytes(CONFIG_UART_PORT, buf, len,
  pdMS_TO_TICKS(timeout_ms))`.
- Negative driver results return 0 / false and log once with `ESP_LOGE`.

### D3. Mock controls — `firmware/xiao/test/test_mock_hal.h` (planner decision)

Test-only header, so it lives in `test/`. Implemented in
`firmware/xiao/test/test_mock_hal.cpp` together with the mock HAL functions.
Fixed-size static storage: 256-byte RX and TX buffers, 512-byte log buffer.
`uart_write` and `log_write` store bytes until their buffer is full and drop
the rest; `uart_write` returns the number stored.

```cpp
namespace obsidian::hal::mock {
void           reset();                     // clock 0, all buffers empty, baud 0
void           set_now_ms(uint32_t ms);
void           advance_ms(uint32_t ms);
uint32_t       uart_baud();                 // last uart_init() value, 0 if never called
void           uart_inject_rx(const uint8_t* data, size_t len);
size_t         uart_tx_len();
const uint8_t* uart_tx_data();
void           uart_tx_clear();
size_t         log_len();                   // bytes passed to log_write since reset
const uint8_t* log_data();
void           log_clear();
}  // namespace obsidian::hal::mock
```

The mock's `uart_init` records the baud and returns true; `uart_read` ignores
`timeout_ms` and returns what is buffered. `firmware/xiao/test/test_main.cpp`
calls `obsidian::hal::mock::reset()` in `setUp()`.

### D4. Utils — `firmware/xiao/include/utils/utils.h`

```cpp
namespace obsidian::utils {
void    log_print(const char* msg);                // hal::log_write(msg, strlen(msg))
void    log_println(const char* msg);              // log_print(msg), then "\n"
void    bit_set(uint32_t* value, uint8_t bit);
void    bit_clear(uint32_t* value, uint8_t bit);
void    bit_toggle(uint32_t* value, uint8_t bit);
bool    bit_test(uint32_t value, uint8_t bit);
int32_t clamp_i32(int32_t value, int32_t lo, int32_t hi);
void    format_hex(uint32_t value, char* buf);     // buf >= 11: "0x" + 8 upper-case digits + NUL
size_t  format_u32(uint32_t value, char* buf, size_t len);  // decimal + NUL; returns digits written, 0 if len too small
}  // namespace obsidian::utils
```

`bit >= 32` is a no-op (and `bit_test` returns false). Shifts use
`uint32_t{1} << bit`. Utils never call `printf`; all output goes through
`hal::log_write`.

### D5. Config — `firmware/xiao/include/config.h`

`CONFIG_UART_PORT 1`, `CONFIG_UART_BAUD 115200`,
`CONFIG_UART_RX_BUF_SIZE 1024`, `CONFIG_UART_TX_BUF_SIZE 1024`,
`CONFIG_LOOP_PERIOD_MS 10`, and every pin macro in the hardware page's
"Firmware Assignments" table, with the same names and values. No `config.cpp`
is needed.

### D6. Stubs, app and boot

`firmware/xiao/include/wifi_mgr.h`, `firmware/xiao/include/uart_if.h`
(global namespace, Doxygen on each):

```cpp
bool wifi_mgr_init();   // returns true
void wifi_mgr_poll();   // does nothing yet
bool uart_if_init();    // return obsidian::hal::uart_init(CONFIG_UART_BAUD);
void uart_if_poll();    // does nothing yet
```

Markers: `// TODO(add-wifi-server):` in `firmware/xiao/src/wifi_mgr.cpp`,
`// TODO(add-xiao-link-manager):` in `firmware/xiao/src/uart_if.cpp`. `uart_if_init`
opening the UART is a planner decision: it makes the "Real UART initializes"
HIL check observable now, and `add-xiao-link-manager` keeps that call.

`firmware/xiao/include/app.h` (global namespace, Doxygen on each):

```cpp
bool   app_init();       // boot sequence below; true when every module init returned true
void   app_loop_once();  // wifi_mgr_poll(); uart_if_poll(); never waits
size_t app_format_summary(uint8_t failures, char* buf, size_t len);
```

`app_format_summary` writes a NUL-terminated line into `buf` and returns its
length in bytes (without the NUL), or writes `""` (when `len > 0`) and returns
0 if it does not fit:
- `failures == 0`: `XIAO firmware initialized — all subsystems ready`
- otherwise: `XIAO firmware initialized — ` + `format_u32(failures)` +
  ` subsystem(s) FAILED`

The dash is U+2014 (3 bytes in UTF-8). Callers use a 64-byte buffer.

`app_init()` in `firmware/xiao/src/app.cpp`, in this order:
1. `log_println("XIAO firmware starting")`
2. `ok = wifi_mgr_init()`; `log_print("wifi_mgr: ")`; `log_println(ok ? "OK" : "FAIL")`; count a failure if not ok
3. the same for `uart_if_init()` with `"uart_if: "`
4. `app_format_summary(failures, line, 64)`; `log_println(line)`
5. return `failures == 0`

`firmware/xiao/src/main.cpp` includes no ESP-IDF header:

```cpp
extern "C" void app_main() {
    app_init();  // result is in the log; keep running either way
    for (;;) {
        app_loop_once();
        obsidian::hal::delay_ms(CONFIG_LOOP_PERIOD_MS);
    }
}
```

Task 1.2 writes a placeholder `main.cpp` whose FreeRTOS include and
`vTaskDelay` sit inside `#ifdef ESP_PLATFORM`; task 4.2 replaces it with the
version above.

### D7. Tests (Unity, env `test_xiao_esp32s3`)

| File | Tests |
| --- | --- |
| `firmware/xiao/test/test_hal.cpp` | `test_hal_delay_advances_clock`, `test_hal_set_now_ms`, `test_hal_log_write_captured`, `test_hal_uart_rx_inject_read`, `test_hal_uart_tx_captured`, `test_hal_uart_read_empty_returns_zero`, `test_hal_uart_init_records_baud`, `test_hal_uart_write_full_returns_accepted`, `test_hal_reset_clears_state` |
| `firmware/xiao/test/test_utils.cpp` | `test_utils_log_print_no_newline`, `test_utils_log_println_appends_newline`, `test_utils_bit_set`, `test_utils_bit_clear`, `test_utils_bit_toggle`, `test_utils_bit_test`, `test_utils_bit_out_of_range`, `test_utils_clamp_i32`, `test_utils_format_hex`, `test_utils_format_u32`, `test_utils_format_u32_short_buffer` |
| `firmware/xiao/test/test_stubs.cpp` | `test_stubs_wifi_mgr_init`, `test_stubs_uart_if_init` (returns true and `mock::uart_baud() == 115200`) |
| `firmware/xiao/test/test_app.cpp` | `test_app_init_returns_true`, `test_app_init_logs_in_order`, `test_app_loop_once_does_not_wait`, `test_app_format_summary_ok`, `test_app_format_summary_failed`, `test_app_format_summary_short_buffer` |

Notes:
- `test_hal_uart_tx_captured` also checks that `uart_read(buf, 8, 0)` returns
  0 afterwards (no echo).
- `test_hal_uart_write_full_returns_accepted`: write 300 bytes, expect 256.
- `test_app_init_logs_in_order` compares `mock::log_data()` with
  `"XIAO firmware starting\nwifi_mgr: OK\nuart_if: OK\nXIAO firmware initialized — all subsystems ready\n"`.
- `test_app_loop_once_does_not_wait`: `set_now_ms(500)`, call
  `app_loop_once()`, expect `now_ms() == 500` and `log_len() == 0`.
- `test_app_format_summary_failed`: `failures = 2`, expect
  `XIAO firmware initialized — 2 subsystem(s) FAILED`.
- `test_app_format_summary_short_buffer`: `len = 10`, expect 0 and `buf[0] == '\0'`.

All are registered with `RUN_TEST` in `firmware/xiao/test/test_main.cpp`.
Running totals: 9 after task 2.2, 20 after 3.1, 22 after 4.1, 28 after 4.2.

### D8. ESP-IDF boundary and lint

The lint step runs host clang-tidy over every `src/**/*.cpp` with only
`-Ifirmware/xiao/include -Ifirmware/shared`, so ESP-IDF headers are not found.
ESP-IDF and FreeRTOS headers may appear only in `src/hal/hal.cpp`,
`src/main.cpp` and adapter files `src/<module>_idf.cpp`, and there only inside
`#ifdef ESP_PLATFORM` … `#endif` together with the code that uses them. An
adapter holds thin calls into ESP-IDF only; the module's logic stays in
`src/<module>.cpp` and is host-tested. Headers in `include/` never include
ESP-IDF headers. The `rules` step of `tools/run-checks.sh` reports violations as
`[xiao-idf-boundary]`. This change ships no adapter files; the first comes
with `add-wifi-server`.

### D9. Layout doc — `docs/reference/layout-xiao.md`

Update to match this design:
- Skeleton: remove the `data/` line; add `include/app.h` (`app_* boot and loop
  pass`) and `src/app.cpp`; the `main.cpp` comment becomes
  `app_main: app_init + loop calling app_loop_once`; the `partitions.csv`
  comment becomes `Partition table (factory app + coredump)`.
- Placement Rules: replace "Hardware access only in `src/hal/hal.cpp`" with
  the D8 rule (HAL, `main.cpp` and `src/<module>_idf.cpp` adapters, inside
  `#ifdef ESP_PLATFORM`; adapters stay out of `build_src_filter`).
- Adding a Module: add a row
  `| src/foo_idf.cpp | Only if foo needs ESP-IDF beyond hal:: — thin calls inside #ifdef ESP_PLATFORM; never in build_src_filter |`.

Group 1 is scaffolding: verify it with `tools/build-firmware.sh xiao`. From group 2 on,
every task leaves `tools/run-checks.sh xiao` passing.

## Risks / Trade-offs

- [ESP-IDF version drift changes build behavior] → the platform is pinned; bump it deliberately.
- [`-Werror` on the board build fails on an ESP-IDF header warning] → fix by narrowing the include, not by dropping `-Werror`; report if impossible.
- [Our `CONFIG_*` macros share a prefix with ESP-IDF's `sdkconfig.h`] → names in D5 don't collide with ESP-IDF 5 options; a new macro must be checked against `sdkconfig.h` before it is added.
- [Boot ROM prints its banner on GPIO43 at every reset, so the ATmega sees junk] → accepted; the link parser in `add-uart-protocol` resyncs on the next start byte.
- [`uart_write` drops bytes when the 1024-byte TX ring is full] → callers check the return value; at 115200 baud the ring drains in ~90 ms, far longer than a link frame.
- [Mock header in `test/` breaks the "headers only in include/" rule] → the rule is about `src/`; the layout doc already says so.

## Open Questions

None.
