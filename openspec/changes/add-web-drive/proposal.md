# Proposal

## Why

Roadmap 005 ends the Foundation stage with end-to-end control: a command
from the phone must reach the ATmega through the XIAO. The page from
`add-web-status` shows the rover but can't send anything. This change adds
simple drive controls that send `D` and `S` over the WebSocket, built so
that roadmap 007's joysticks can drive several axes at once without
replacing them. The ATmega has no Mecanum kinematics until roadmap 010, so
the wheels don't turn yet; the HIL checks watch the commands instead.
Part 3 of 3 of the Basic Web Interface (roadmap 005).

## What Changes

- Add `protocol.js`: builds `D <thrust> <strafe> <yaw> <gimbal>` frames
  (whole numbers limited to ±1000, checked against `PROTOCOL_DRIVE_MAX` in
  `firmware/shared/protocol.h`) and `S`.
- Add `drive.js`: the drive state. It takes any mix of the four axes, sends
  `D` at once and every 100 ms while any axis is non-zero, and sends one `S`
  on release. It also has the failsafe hooks (window blur, page hide, tab
  hidden).
- Add `buttons.js`: six press-and-hold buttons (forward, back, strafe
  left/right, turn left/right) at the speed slider's value. The last pressed
  button still held wins. `pointercancel` and lost pointer capture release.
- Add the drive pad, a speed slider (0–1000, step 50, always starts at 300)
  and a STOP bar pinned to the bottom of the screen. Drive buttons work only
  while this page holds the controller slot. Opening the settings dialog
  releases them.
- Create `GLOSSARY.md` with the drive axis signs: positive thrust =
  forward, strafe = right, yaw = turn right (clockwise seen from above),
  gimbal = tilt up.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `xiao-web-ui`: adds "Drive frames", "Drive state", "Drive buttons",
  "Speed slider", "STOP bar" and "Failsafe release".

## Impact

- New: `firmware/xiao/web/protocol.js`, `firmware/xiao/web/drive.js`,
  `firmware/xiao/web/buttons.js`, `firmware/xiao/test-web/protocol.test.mjs`,
  `drive.test.mjs`, `buttons.test.mjs`, `GLOSSARY.md`.
- Changed: `firmware/xiao/web/index.html`, `firmware/xiao/web/app.css`,
  `firmware/xiao/web/main.js`, `firmware/xiao/include/web_assets.def`,
  `firmware/xiao/src/CMakeLists.txt`.
- No firmware behavior changes and no new dependencies.
- Out of scope, and the change that picks it up:
  - Joysticks and combined-axis input: roadmap 007 (which writes all four
    axes through `drive.js`).
  - Wheel motion: roadmap 010 (Mecanum kinematics on the ATmega).
  - Gimbal control: roadmap 012. The buttons always send gimbal 0.
- HIL (user): on a laptop, the browser's WebSocket frame view shows
  `D 300 0 0 0` about every 100 ms while Forward is held and one `S` on
  release; each button sends its axis and sign; switching tabs or windows
  while holding sends `S`; the STOP bar sends `S`; on a phone, holding a
  button and sliding the finger off or getting a system gesture stops the
  frames; a second device can't drive.
