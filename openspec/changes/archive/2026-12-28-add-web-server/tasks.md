# Tasks

## 1. Shared state

- [x] 1.1 Add `critical_enter`/`critical_exit` per design D1 to `firmware/xiao/include/hal/hal.h` and `firmware/xiao/src/hal/hal.cpp`, add `critical_depth`/`critical_enter_count` to `firmware/xiao/test/test_mock_hal.h` and `firmware/xiao/test/test_mock_hal.cpp`, and add `test_hal_critical_section_depth` from design D10 to `firmware/xiao/test/test_hal.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [x] 1.2 Add `link_reason_t`, `link_state_t`, `g_peer_version` and `link_mgr_get_state` per design D2 to `firmware/xiao/include/link_mgr.h` and `firmware/xiao/src/link_mgr.cpp`, and add the task 1.2 tests from design D10 to `firmware/xiao/test/test_link_mgr.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 2. Status

- [x] 2.1 Add the design D3 constants to `firmware/xiao/include/config.h`, create `firmware/xiao/include/web_status.h` and `firmware/xiao/src/web_status.cpp` per design D3, append `+<web_status.cpp>` to `build_src_filter` in `firmware/xiao/platformio.ini`, and create `firmware/xiao/test/test_web_status.cpp` with the task 2.1 tests from design D10, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 3. Web server

- [x] 3.1 Add the design D4 constants to `firmware/xiao/include/config.h`, create `firmware/xiao/include/web_server_idf.h` per design D4, and add its fake and controls to `firmware/xiao/test/test_mock_net.cpp` and `firmware/xiao/test/test_mock_net.h` and add `test_net_mock_web_defaults` from design D10 to `firmware/xiao/test/test_net_mock.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [x] 3.2 Create `firmware/xiao/include/web_server.h` and `firmware/xiao/src/web_server.cpp` per design D5, append `+<web_server.cpp>` to `build_src_filter` in `firmware/xiao/platformio.ini`, and create `firmware/xiao/test/test_web_server.cpp` with the `inject_telemetry` helper and the task 3.2 tests from design D10, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [x] 3.3 Wire `web_server_init()`/`web_server_poll()` into `firmware/xiao/src/app.cpp` per design D8 and update `test_app_init_logs_in_order` in `firmware/xiao/test/test_app.cpp`; verify `tools/run-checks.sh xiao` passes.
- [x] 3.4 Create `firmware/xiao/web/index.html` per design D7 and `firmware/xiao/src/web_server_idf.cpp` per design D6, add `EMBED_TXTFILES ../web/index.html` to `firmware/xiao/src/CMakeLists.txt`, and update `docs/reference/layout-xiao.md` per design D9; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## HIL checks (user)

With `add-wifi-ap` working and a laptop or phone joined to the AP:

- At boot the XIAO log shows `web: http server on port 80` and `web_server: OK`.
- A browser at `http://192.168.4.1/` shows "Obsidian rover" and a status JSON that refreshes every second.
- `curl -i http://192.168.4.1/status` returns `200`, `Content-Type: application/json`, `Cache-Control: no-store`, and `"link":true` with battery values while the ATmega runs.
- With the UART wires unplugged, `/status` shows `"err":"link_down"` and `motor controller silent for … ms`, and the number grows between calls; replugged, `"err":""` returns within about 1 s.
- With the browser page open for a minute, the XIAO neither panics nor resets, and the log keeps showing `telemetry …` lines with no `link down`.
