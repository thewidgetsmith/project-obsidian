# Tasks

## 1. mDNS module

- [ ] 1.1 Add the design D1 constants to `firmware/xiao/include/config.h`, create `firmware/xiao/include/mdns_svc_idf.h` per design D2, and add its fake and controls to `firmware/xiao/test/test_mock_net.cpp` and `firmware/xiao/test/test_mock_net.h` and add `test_net_mock_mdns_defaults` from design D7 to `firmware/xiao/test/test_net_mock.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 1.2 Create `firmware/xiao/include/mdns_svc.h` and `firmware/xiao/src/mdns_svc.cpp` per design D3, append `+<mdns_svc.cpp>` to `build_src_filter` in `firmware/xiao/platformio.ini`, and create `firmware/xiao/test/test_mdns_svc.cpp` with the task 1.2 tests from design D7, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 2. Dependency and wiring

- [ ] 2.1 Create `firmware/xiao/src/idf_component.yml` and `firmware/xiao/src/mdns_svc_idf.cpp` per designs D4 and D5, add `managed_components/` to `.gitignore`, add the "Managed components" section to `docs/reference/toolchain.md` per design D4, and run `tools/run-checks.sh xiao --all-files` so the build writes `firmware/xiao/dependencies.lock` (it must be in the commit); verify it prints `VERIFY PASS` and `git status --short` lists no `managed_components/` path.
- [ ] 2.2 Wire `mdns_svc_init()` into `firmware/xiao/src/app.cpp` per design D6 and update `test_app_init_logs_in_order` in `firmware/xiao/test/test_app.cpp`; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## HIL checks (user)

With `add-captive-portal` working:

- At boot the XIAO log shows `mdns: obsidian.local` and `mdns_svc: OK`.
- On a phone or laptop joined to the AP, `http://obsidian.local/` opens the placeholder page.
- `dns-sd -B _http._tcp` (macOS) or `avahi-browse -rt _http._tcp` (Linux) on a laptop joined to the AP lists `Obsidian rover` on port 80.
- The captive-portal sign-in sheet, `websocat` control and the link to the ATmega still work.
