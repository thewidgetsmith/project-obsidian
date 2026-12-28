# Proposal

## Why

The page from `add-web-assets` shows nothing about the rover yet. The
operator needs to see whether the phone is connected, whether the rover's
drive controller (the ATmega) is answering, the battery, and, when
something inside the rover is wrong, a plain message pointing at the
rover's hardware, with the technical detail in the browser console for
troubleshooting. This change connects the page to the XIAO's WebSocket and
shows that status. Part 2 of 3 of the Basic Web Interface (roadmap 005).

## What Changes

- Add `errors.js`: a table from status `err` codes to operator messages (a
  new code is one more row), a fallback message for unknown codes, and a
  console logger that writes `[obsidian] <code> <detail>` once each time the
  code changes.
- Add `reconnect.js`: the reconnect backoff, 0.5 s, 1 s, 2 s, then every 4 s.
- Add `status.js`: turns the status JSON into what the panel shows (volts,
  amps, link, controller, flag badges whose bits are checked against
  `firmware/shared/protocol.h`), the API version check and the 1500 ms stale
  rule.
- Add `link.js`: the WebSocket to `/ws` with reconnect. On close code 4001
  ("controller busy") it stops reconnecting and polls `GET /status` every
  1 s until the operator taps "Take over when free".
- Add the connection indicator, status panel, error banner, version banner
  and busy banner to the page.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `xiao-web-ui`: adds "Connection", "Status panel", "Stale status", "Error
  messages", "API version check" and "Controller busy".

## Impact

- New: `firmware/xiao/web/errors.js`, `firmware/xiao/web/reconnect.js`,
  `firmware/xiao/web/status.js`, `firmware/xiao/web/link.js`, and
  `firmware/xiao/test-web/errors.test.mjs`, `reconnect.test.mjs`,
  `status.test.mjs`, `link.test.mjs`.
- Changed: `firmware/xiao/web/index.html`, `firmware/xiao/web/app.css`,
  `firmware/xiao/web/main.js`, `firmware/xiao/include/web_assets.def`,
  `firmware/xiao/src/CMakeLists.txt`.
- No firmware behavior changes and no new dependencies.
- Out of scope, and the change that picks it up:
  - Sending drive commands, the STOP bar, failsafe events: `add-web-drive`.
  - Taking control away from another device: not planned. "Take over when
    free" only retries.
  - The HUD and the video background: roadmap 006 and 009.
- HIL (user): with the ATmega running, the page shows Connected, the link Up
  and live battery values; unplugging the UART wires shows the drive
  controller message and logs `[obsidian] link_down …` once in the console;
  rebooting the XIAO shows Reconnecting… and the page recovers on its own; a
  second phone shows the busy banner with live status, and takes over after
  the first phone closes its page.
