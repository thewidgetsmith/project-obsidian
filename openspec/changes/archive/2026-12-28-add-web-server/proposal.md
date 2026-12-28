# Proposal

## Why

With the rover's access point up (`add-wifi-ap`), the phone needs something
to talk to. This change starts an HTTP server on the XIAO that serves a
placeholder page and a machine-readable status, including why the link to
the motor controller is down when it is. The status gives the web UI
(roadmap 005) everything it needs to tell the operator that the rover has an
internal hardware problem, and gives the user a `curl`-able check today.
Part 2 of 5 of the XIAO Wi-Fi web server (roadmap 004).

## What Changes

- Add a shared critical section to the HAL (`hal::critical_enter` /
  `hal::critical_exit`), so the main loop and the HTTP server's task can
  share small structs safely.
- Add `link_mgr_get_state()`: whether the link is up, and if not why
  (no reply, or protocol version mismatch), how long the ATmega has been
  silent and its reported protocol version.
- Add `web_status`: a pure formatter for the status JSON, with a stable
  error code (`""`, `link_down`, `link_version`) and a technical detail
  sentence.
- Add `web_server`: starts the HTTP server through a thin adapter, publishes a
  status snapshot from the main loop every 100 ms, and formats `/status` from
  that snapshot on the server's task.
- Serve `/` from a placeholder HTML file embedded in the firmware, and
  `GET /status` as JSON.
- Initialize `web_server` at boot after `link_mgr`, and poll it in the main
  loop before `link_mgr`.

## Capabilities

### New Capabilities

- `xiao-web-server`: the HTTP server, the placeholder page, the status JSON
  and its error codes, and the main-loop snapshot.

### Modified Capabilities

- `xiao-link-manager`: adds "Link state detail" (`link_mgr_get_state`).
- `xiao-hal`: adds "Critical sections".

## Impact

- New: `firmware/xiao/include/web_status.h`, `firmware/xiao/src/web_status.cpp`,
  `firmware/xiao/include/web_server.h`, `firmware/xiao/src/web_server.cpp`,
  `firmware/xiao/include/web_server_idf.h`, `firmware/xiao/src/web_server_idf.cpp`,
  `firmware/xiao/web/index.html`, `firmware/xiao/test/test_web_status.cpp`,
  `firmware/xiao/test/test_web_server.cpp`.
- Changed: `firmware/xiao/include/hal/hal.h`, `firmware/xiao/src/hal/hal.cpp`,
  `firmware/xiao/test/test_mock_hal.h`, `firmware/xiao/test/test_mock_hal.cpp`,
  `firmware/xiao/test/test_hal.cpp`, `firmware/xiao/include/link_mgr.h`,
  `firmware/xiao/src/link_mgr.cpp`, `firmware/xiao/test/test_link_mgr.cpp`,
  `firmware/xiao/include/config.h`, `firmware/xiao/test/test_mock_net.h`,
  `firmware/xiao/test/test_mock_net.cpp`, `firmware/xiao/test/test_net_mock.cpp`, `firmware/xiao/src/app.cpp`,
  `firmware/xiao/test/test_app.cpp`, `firmware/xiao/test/test_main.cpp`,
  `firmware/xiao/platformio.ini`, `firmware/xiao/src/CMakeLists.txt`,
  `docs/reference/layout-xiao.md`.
- No new third-party dependencies (`esp_http_server` is part of ESP-IDF).
- Out of scope, and the change that picks it up:
  - WebSocket control and status pushes: `add-web-control`.
  - Redirecting unknown paths and phone connectivity probes:
    `add-captive-portal` (until then they get the server's default 404).
  - The real web UI and the operator-facing error messages: roadmap 005.
- HIL (user): `http://192.168.4.1/` shows the placeholder page with a status
  that updates; `curl http://192.168.4.1/status` returns the JSON with
  `"link":true` and battery values while the ATmega runs; with the UART wires
  unplugged it returns `"err":"link_down"` and a growing `silent for … ms`
  detail; the link stays up and the main loop keeps running while a browser
  polls `/status`.
