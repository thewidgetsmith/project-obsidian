# Proposal

## Why

Roadmap 004 left a placeholder page. The real web UI (roadmap 005) is
several small JavaScript modules, and each needs to be served by the
firmware and unit-tested on the host without ending up on the ESP32. This
change builds that foundation and ships the first real page: a header with
a settings cog whose dialog helps the operator leave the phone's
stripped-down captive-portal window for the regular browser.
Part 1 of 3 of the Basic Web Interface (roadmap 005).

## What Changes

- Add a `test:web` step to `tools/run-checks.sh`: `node --check` on every
  page script, then Node's built-in `node:test` runner with line coverage;
  every script except `main.js` needs at least 90 % line coverage. No npm
  packages.
- Add three rules to `tools/check-conventions.py`: `web-offline` (no
  external URLs in page files), `web-assets` (every page file is listed in
  the asset table and embedded, and nothing from `test-web/` is) and
  `web-test` (every page script except `main.js` has a test file).
- Add `wifi_mgr_ssid()` and an `ssid` field at the end of the status JSON
  (`v` stays 1: nothing is removed). Raise `CONFIG_WEB_STATUS_BUF_SIZE` to 256.
- Add `web_assets`: one table, `firmware/xiao/include/web_assets.def`, lists
  every served file once; a host-tested lookup maps a URL path to it.
- Serve `/` and `/assets/*` from that table, with the right content type and
  `Cache-Control: no-cache`; a path not in the table gets a plain 404.
- Replace the placeholder page with `index.html`, `app.css`, `main.js` and
  `settings.js`: a dark, mobile-first page with a settings cog that opens a
  dialog with the "open in browser" help.

## Capabilities

### New Capabilities

- `xiao-web-ui`: the browser page. This change adds the settings dialog;
  `add-web-status` and `add-web-drive` add the rest.

### Modified Capabilities

- `dev-tooling`: adds "Web page tests", "Web pages stay offline", "Web files are served" and "Web scripts have tests".
- `xiao-wifi-ap`: adds "Network name readable".
- `xiao-web-server`: removes "Placeholder page"; adds "Web page and assets";
  modifies "Status JSON" and "Status error codes" (the `ssid` field).

## Impact

- New: `firmware/xiao/include/web_assets.h`, `firmware/xiao/include/web_assets.def`,
  `firmware/xiao/src/web_assets.cpp`, `firmware/xiao/test/test_web_assets.cpp`,
  `firmware/xiao/web/app.css`, `firmware/xiao/web/main.js`,
  `firmware/xiao/web/settings.js`, `firmware/xiao/test-web/settings.test.mjs`.
- Changed: `tools/run-checks.sh`, `tools/check-conventions.py`,
  `tools/README.md`, `AGENTS.md`, `docs/reference/layout-xiao.md`,
  `firmware/xiao/include/wifi_mgr.h`, `firmware/xiao/src/wifi_mgr.cpp`,
  `firmware/xiao/test/test_wifi_mgr.cpp`, `firmware/xiao/include/web_status.h`,
  `firmware/xiao/src/web_status.cpp`, `firmware/xiao/test/test_web_status.cpp`,
  `firmware/xiao/src/web_server.cpp`, `firmware/xiao/test/test_web_server.cpp`,
  `firmware/xiao/include/config.h`, `firmware/xiao/test/test_main.cpp`,
  `firmware/xiao/platformio.ini`, `firmware/xiao/src/CMakeLists.txt`,
  `firmware/xiao/src/web_server_idf.cpp`, `firmware/xiao/web/index.html`.
- No new third-party dependencies: Node 22 and `node:test` are already in
  the dev container.
- Out of scope, and the change that picks it up:
  - Connection indicator, status panel, error messages, busy banner:
    `add-web-status`.
  - Drive buttons, speed slider, STOP bar, failsafe events: `add-web-drive`.
  - Video, joysticks and HUD: roadmap 006–009.
- HIL (user): the page loads at `http://192.168.4.1/` on an Android phone
  and an iPhone, in the browser and in the captive-portal window; the cog
  opens the settings dialog, which shows the rover's SSID; Copy copies the
  address; Open in browser opens it in the regular browser where the phone
  allows it; `curl -i http://192.168.4.1/assets/app.css` returns `200`,
  `text/css` and `Cache-Control: no-cache`; `curl -i
  http://192.168.4.1/assets/nope.js` returns `404`, not the portal redirect.
