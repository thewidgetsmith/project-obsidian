# Proposal

## Why

The operator drives the rover from a phone. Joystick input must reach the
motor controller with little delay, the rover must stop by itself when the
phone goes away, and only one phone may drive at a time. This change adds the
server side of that control channel, a WebSocket on the HTTP server from
`add-web-server`, so it can be exercised from a laptop with a command-line
WebSocket client before the web UI (roadmap 005) exists. Part 3 of 5 of the
XIAO Wi-Fi web server (roadmap 004).

## What Changes

- Add `web_cmd`: a pure parser for one-line text commands, `<VERB> [arg …]`,
  driven by a table of verbs (`D` drive with four values in ±1000, `S` stop),
  so a later feature (say, `L 1` for a headlight) adds one table row and one
  handler. Unknown verbs are ignored and counted, never errors.
- Add `web_ctl`: the controller slot (the first WebSocket to connect gets it;
  others are closed with code 4001 "controller busy"), a mailbox that the
  server's task fills and the main loop drains, and the control-loss stop:
  no valid command for 300 ms, or the controller's socket closing, sends
  `STOP` to the ATmega. Drive commands while the link is down set a zero
  drive.
- `web_server_poll()` runs the control logic and pushes the status JSON
  (with `"ctl":true`) to the controller every 500 ms.
- The adapter handles `/ws`: handshake, text frames, socket close, and
  asynchronous sends.

## Capabilities

### New Capabilities

- `xiao-web-control`: the command grammar and table, the controller slot,
  drive and stop handling, the control-loss stop, and the status push.

### Modified Capabilities

None. (`xiao-web-server` already defines `ctl` in the status JSON; this
change sets it for the controller's pushes.)

## Impact

- New: `firmware/xiao/include/web_cmd.h`, `firmware/xiao/src/web_cmd.cpp`,
  `firmware/xiao/include/web_ctl.h`, `firmware/xiao/src/web_ctl.cpp`,
  `firmware/xiao/test/test_web_cmd.cpp`, `firmware/xiao/test/test_web_ctl.cpp`.
- Changed: `firmware/xiao/include/config.h`, `firmware/xiao/include/web_server_idf.h`,
  `firmware/xiao/src/web_server_idf.cpp`, `firmware/xiao/src/web_server.cpp`,
  `firmware/xiao/test/test_web_server.cpp`, `firmware/xiao/test/test_mock_net.h`,
  `firmware/xiao/test/test_mock_net.cpp`, `firmware/xiao/test/test_net_mock.cpp`, `firmware/xiao/test/test_main.cpp`,
  `firmware/xiao/platformio.ini`, `firmware/xiao/sdkconfig.defaults`.
- No new third-party dependencies (WebSocket support is part of
  `esp_http_server`, enabled with `CONFIG_HTTPD_WS_SUPPORT`).
- Out of scope, and the change that picks it up:
  - The joystick page that sends these commands: roadmap 005 (and 007/008).
  - Captive portal and `obsidian.local`: `add-captive-portal`, `add-mdns`.
  - Any command beyond `D` and `S` (lights, gimbal presets): the feature that
    needs it.
- HIL (user), with `websocat ws://192.168.4.1/ws` from a laptop on the AP:
  the status JSON arrives every 500 ms with `"ctl":true`; typing
  `D 300 0 0 0` repeatedly shows matching `cmd 01` lines on the ATmega debug
  log; stopping typing for over 300 ms, or quitting `websocat`, makes the
  XIAO log `web: control timeout` or `web: controller disconnected` and the
  ATmega receive `STOP`; a second `websocat` is closed with 4001
  `controller busy` while the first is connected.
