# Tasks

## 1. Wi-Fi access point

- [x] 1.1 Create `firmware/xiao/include/wifi_mgr_idf.h` per design D1, and `firmware/xiao/test/test_mock_net.h` and `firmware/xiao/test/test_mock_net.cpp` per design D5, and create `firmware/xiao/test/test_net_mock.cpp` with `test_net_mock_defaults` from design D7; in `firmware/xiao/test/test_main.cpp` call `mock_net::reset()` in `setUp()` and register the test; update `docs/reference/layout-xiao.md` per design D6; verify `tools/run-checks.sh xiao` passes.
- [x] 1.2 Add the design D3 constants to `firmware/xiao/include/config.h`, declare and implement `wifi_mgr_format_ssid` and the `static_assert` from design D4 in `firmware/xiao/include/wifi_mgr.h` and `firmware/xiao/src/wifi_mgr.cpp` (leave `wifi_mgr_init`/`wifi_mgr_poll` as they are), and create `firmware/xiao/test/test_wifi_mgr.cpp` with the task 1.2 tests from design D7, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [x] 1.3 Implement `wifi_mgr_init()` and `wifi_mgr_poll()` in `firmware/xiao/src/wifi_mgr.cpp` per design D4 (update the comments in `firmware/xiao/include/wifi_mgr.h`), add the task 1.3 tests from design D7 to `firmware/xiao/test/test_wifi_mgr.cpp`, delete `firmware/xiao/test/test_stubs.cpp` and its entries in `firmware/xiao/test/test_main.cpp`, and update `test_app_init_logs_in_order` in `firmware/xiao/test/test_app.cpp` per design D7; verify `tools/run-checks.sh xiao` passes.
- [x] 1.4 Create `firmware/xiao/src/wifi_mgr_idf.cpp` per design D2; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS` (the `build:xiao` step compiles the adapter).

## HIL checks (user)

With the ATmega running its current firmware and the link wired:

- At boot the XIAO log shows `wifi: AP obsidian-XXXX channel 6` and `wifi_mgr: OK`, and no panic or reset follows.
- A phone sees `obsidian-XXXX`, joins it with the password `0b51d1a0`, and gets an address in 192.168.4.x.
- The XIAO log shows `wifi: stations 1` within about 1 s of the phone joining and `wifi: stations 0` after it leaves.
- The XIAO log keeps showing `telemetry …` lines and no `link down` while the phone joins and leaves.

All four performed by the user on 2026-12-28 (firmware flashed, phone joined); all passed.
