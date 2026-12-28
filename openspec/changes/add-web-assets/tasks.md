# Tasks

## 1. Web test step

- [ ] 1.1 Add `WEB_COVERAGE_MIN`, `web_tests()` and `test_web()` to `tools/run-checks.sh`, and call `has_board xiao && test_web` in the test block, per design D1; verify `tools/run-checks.sh xiao` passes and prints `SKIP  test:web       no firmware/xiao/test-web/*.test.mjs`.

## 2. SSID in the status

- [ ] 2.1 Add `wifi_mgr_ssid()` per design D3 to `firmware/xiao/include/wifi_mgr.h` and `firmware/xiao/src/wifi_mgr.cpp`, and add the task 2.1 tests from design D10 to `firmware/xiao/test/test_wifi_mgr.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 2.2 Add the `ssid` field and format per design D4 to `firmware/xiao/include/web_status.h` and `firmware/xiao/src/web_status.cpp`, set `CONFIG_WEB_STATUS_BUF_SIZE` to 256 in `firmware/xiao/include/config.h`, update the four expected strings and add the task 2.2 tests from design D10 in `firmware/xiao/test/test_web_status.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 2.3 Set the snapshot's SSID per design D5 in `firmware/xiao/src/web_server.cpp`, update the two tests and add `test_web_server_status_has_ssid` per design D10 in `firmware/xiao/test/test_web_server.cpp`, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.

## 3. Asset table and serving

- [ ] 3.1 Create `firmware/xiao/include/web_assets.def` with only its comment and the `index_html` line, `firmware/xiao/include/web_assets.h` and `firmware/xiao/src/web_assets.cpp` per design D6, append `+<web_assets.cpp>` to `build_src_filter` in `firmware/xiao/platformio.ini`, and create `firmware/xiao/test/test_web_assets.cpp` with the task 3.1 tests from design D10, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes.
- [ ] 3.2 Serve `/` and `/assets/*` from the table per design D7 in `firmware/xiao/src/web_server_idf.cpp`, and list `EMBED_TXTFILES` one per line in `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## 4. Page

- [ ] 4.1 Create `firmware/xiao/web/settings.js` per design D8 and `firmware/xiao/test-web/settings.test.mjs` with the tests from design D10, add the `settings_js` line to `firmware/xiao/include/web_assets.def` and `../web/settings.js` to `EMBED_TXTFILES` in `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao` passes with `PASS  test:web`.
- [ ] 4.2 Replace `firmware/xiao/web/index.html` and create `firmware/xiao/web/app.css` and `firmware/xiao/web/main.js` per design D8, add the `app_css` and `main_js` lines to `firmware/xiao/include/web_assets.def` and both files to `EMBED_TXTFILES` in `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## 5. Rules and docs

- [ ] 5.1 Add the `web-offline`, `web-assets` and `web-test` rules per design D2 to `tools/check-conventions.py`. Verify that `tools/check-conventions.py xiao` prints `rules: OK`. Then create a scratch `firmware/xiao/web/tmp.js` containing `// https://cdn.example.com/x.js`, check that the output has a `[web-offline]`, a `[web-assets]` and a `[web-test]` line, and delete the file. Finally verify `tools/run-checks.sh xiao` passes.
- [ ] 5.2 Update `AGENTS.md`, `docs/reference/layout-xiao.md` and `tools/README.md` per design D9; verify `tools/run-checks.sh` passes.

## HIL checks (user)

With all of roadmap 004 working and a phone or laptop joined to the AP:

- `http://192.168.4.1/` shows the dark page with "Obsidian" and the cog, in Chrome on Android, Safari on an iPhone (iOS 16 or later), and each phone's captive-portal window; the browser's developer tools (on a laptop) show no failed requests.
- The cog opens the settings dialog; it shows `obsidian-XXXX` matching the rover's SSID; ×, a backdrop tap and Escape (laptop) each close it.
- In each phone's captive-portal window: Copy shows "Address copied." and the address pastes into the regular browser, where the page loads; Open in browser either opens the page in the regular browser or shows "Your phone blocked this. Copy the address instead."
- `curl -i http://192.168.4.1/assets/app.css` returns `200`, `Content-Type: text/css; charset=utf-8` and `Cache-Control: no-cache`.
- `curl -i http://192.168.4.1/assets/nope.js` returns `404` with no `Location` header; `curl -i http://192.168.4.1/nope` still returns the `303` portal redirect.
- `curl http://192.168.4.1/status` ends with `"ssid":"obsidian-XXXX"}`.
