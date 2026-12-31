# Tasks

## 1. Commands

- [x] 1.1 Add the design D1 constants to `firmware/xiao/include/config.h`, create `firmware/xiao/include/web_cmd.h` and `firmware/xiao/src/web_cmd.cpp` per design D2, append `+<web_cmd.cpp>` to `build_src_filter` in `firmware/xiao/platformio.ini`, and create `firmware/xiao/test/test_web_cmd.cpp` with the task 1.1 tests from design D7, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 2. Control state

- [x] 2.1 Create `firmware/xiao/include/web_ctl.h` and `firmware/xiao/src/web_ctl.cpp` per design D3 with every function except `web_ctl_poll` (defined empty with its TODO marker), append `+<web_ctl.cpp>` to `build_src_filter` in `firmware/xiao/platformio.ini`, and create `firmware/xiao/test/test_web_ctl.cpp` with the `take_tx_frames` and `bring_link_up` helpers and the task 2.1 tests from design D7, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 2.2 Implement `web_ctl_poll` and `apply_command` in `firmware/xiao/src/web_ctl.cpp` per design D3 (remove the TODO marker), and add the task 2.2 tests from design D7 to `firmware/xiao/test/test_web_ctl.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 3. Server

- [ ] 3.1 Add `web_server_idf_send_text` per design D4 to `firmware/xiao/include/web_server_idf.h`, and its fake and controls to `firmware/xiao/test/test_mock_net.cpp` and `firmware/xiao/test/test_mock_net.h` and add `test_net_mock_ws_defaults` from design D7 to `firmware/xiao/test/test_net_mock.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 3.2 Update `firmware/xiao/src/web_server.cpp` per design D5 and add the task 3.2 tests from design D7 to `firmware/xiao/test/test_web_server.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 3.3 Add `CONFIG_HTTPD_WS_SUPPORT=y` to `firmware/xiao/sdkconfig.defaults` and the `/ws` handler, `on_close`, and `web_server_idf_send_text` to `firmware/xiao/src/web_server_idf.cpp` per design D6; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## HIL checks (user)

With `add-web-server` working, a laptop joined to the AP with `websocat` installed, the ATmega running with motor power on and the wheels off the ground:

- `websocat ws://192.168.4.1/ws` prints a status JSON with `"ctl":true` about twice a second, and the XIAO logs `web: controller connected`.
- Sending `D 300 0 0 0` lines every ~50 ms (for example `while sleep 0.05; do echo 'D 300 0 0 0'; done | websocat ws://192.168.4.1/ws`) turns the wheels forward, and the ATmega debug log shows `cmd 01` lines.
- Stopping the sender: within about 300 ms the XIAO logs `web: control timeout` and the wheels stop.
- Quitting `websocat`: the XIAO logs `web: controller disconnected` and the wheels stop.
- A second `websocat` connecting while the first is connected is closed with code 4001 `controller busy`, and the XIAO logs `web: client refused`; the first keeps driving.
- With the UART wires unplugged while driving, the pushed status shows `"link":false,"err":"link_down"`; after replugging, the wheels move only once new `D` lines arrive.
