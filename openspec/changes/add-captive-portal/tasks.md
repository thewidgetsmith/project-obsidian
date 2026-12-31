# Tasks

## 1. DNS responder

- [x] 1.1 Add the design D1 constants to `firmware/xiao/include/config.h`, create `firmware/xiao/include/captive_dns.h` and `firmware/xiao/src/captive_dns.cpp` with `captive_dns_build_reply` per design D2, append `+<captive_dns.cpp>` to `build_src_filter` in `firmware/xiao/platformio.ini`, and create `firmware/xiao/test/test_captive_dns.cpp` with the `make_query` helper and the task 1.1 tests from design D8, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [x] 1.2 Create `firmware/xiao/include/captive_dns_idf.h` per design D3, and add its fake and controls to `firmware/xiao/test/test_mock_net.cpp` and `firmware/xiao/test/test_mock_net.h` and add `test_net_mock_dns_defaults` from design D8 to `firmware/xiao/test/test_net_mock.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 1.3 Add `captive_dns_init`, `captive_dns_poll` and `captive_dns_reply_count` per design D4 to `firmware/xiao/include/captive_dns.h` and `firmware/xiao/src/captive_dns.cpp`, and add the task 1.3 tests from design D8 to `firmware/xiao/test/test_captive_dns.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 2. Wiring

- [ ] 2.1 Wire `captive_dns_init()`/`captive_dns_poll()` into `firmware/xiao/src/app.cpp` per design D7 and update `test_app_init_logs_in_order` in `firmware/xiao/test/test_app.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 2.2 Create `firmware/xiao/src/captive_dns_idf.cpp` per design D5, add the `redirect_404` handler to `firmware/xiao/src/web_server_idf.cpp` per design D6, and add `CONFIG_LWIP_MAX_SOCKETS=16` to `firmware/xiao/sdkconfig.defaults` per design D1; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## HIL checks (user)

With `add-web-control` working:

- At boot the XIAO log shows `dns: captive portal on 192.168.4.1` and `captive_dns: OK`.
- On a laptop joined to the AP, `nslookup example.com 192.168.4.1` answers `192.168.4.1`, and `curl -i http://192.168.4.1/generate_204` returns `303 See Other` with `Location: http://192.168.4.1/` and a body.
- An Android phone joining the AP pops up a sign-in sheet (or a "Sign in to network" notification that opens it) showing the placeholder page within a few seconds.
- An iPhone joining the AP pops up the sign-in sheet showing the placeholder page within a few seconds.
- With phones joined and probing, `websocat` control and the link to the ATmega keep working (no `link down`, no reset).
