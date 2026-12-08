# Tasks

## 1. Project skeleton

- [x] 1.1 Create `firmware/xiao/platformio.ini`, `firmware/xiao/CMakeLists.txt`, `firmware/xiao/src/CMakeLists.txt`, `firmware/xiao/sdkconfig.defaults`, `firmware/xiao/partitions.csv` and `firmware/xiao/.clang-tidy` exactly as in design D1 (platform pinned to the version in `tools/container/versions.env`); verify the files exist.
- [x] 1.2 Create `firmware/xiao/include/config.h` per design D5 and a placeholder `firmware/xiao/src/main.cpp` whose `extern "C" void app_main()` loops forever on `vTaskDelay(pdMS_TO_TICKS(1000))`, with the FreeRTOS includes and the call inside `#ifdef ESP_PLATFORM` (design D6, D8); verify `tools/build-firmware.sh xiao` passes.
- [ ] 1.3 Update `docs/reference/layout-xiao.md` per design D9; verify `tools/run-checks.sh xiao` passes (docs step).

## 2. HAL and mock

- [ ] 2.1 Create `firmware/xiao/include/hal/hal.h` and `firmware/xiao/src/hal/hal.cpp` per design D2 (ESP-IDF code inside `#ifdef ESP_PLATFORM`, design D8); verify `tools/build-firmware.sh xiao` passes.
- [ ] 2.2 Create `firmware/xiao/test/test_mock_hal.h` and `firmware/xiao/test/test_mock_hal.cpp` per design D3, `firmware/xiao/test/test_main.cpp` (Unity runner; `setUp()` calls `obsidian::hal::mock::reset()`, empty `tearDown()`), and `firmware/xiao/test/test_hal.cpp` with the `test_hal_*` tests from design D7; verify `tools/run-checks.sh xiao` passes with 9 tests.

## 3. Utils

- [ ] 3.1 Create `firmware/xiao/include/utils/utils.h` and `firmware/xiao/src/utils/utils.cpp` per design D4, and `firmware/xiao/test/test_utils.cpp` with the `test_utils_*` tests from design D7, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes with 20 tests.

## 4. Modules and boot

- [ ] 4.1 Create `firmware/xiao/include/wifi_mgr.h`, `firmware/xiao/src/wifi_mgr.cpp`, `firmware/xiao/include/uart_if.h`, `firmware/xiao/src/uart_if.cpp` per design D6, and `firmware/xiao/test/test_stubs.cpp` with the `test_stubs_*` tests from design D7, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes with 22 tests.
- [ ] 4.2 Create `firmware/xiao/include/app.h` and `firmware/xiao/src/app.cpp` per design D6, replace `firmware/xiao/src/main.cpp` with the D6 version, and add `firmware/xiao/test/test_app.cpp` with the `test_app_*` tests from design D7, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS` with 28 tests.

## HIL checks (user)

- Firmware boots and prints init status on the USB console.
- Console shows `wifi_mgr: OK` and `uart_if: OK`, with no panic.
- Console shows `XIAO firmware initialized — all subsystems ready`.
- Main loop runs for at least 60 s with no reset, watchdog message or core dump.

## Workflow follow-up

- Archive after the user confirms the HIL checks.
