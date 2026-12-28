# Tasks

Each new script also gets its `WEB_ASSET` line at the end of `firmware/xiao/include/web_assets.def` and its `../web/<name>.js` entry at the end of `EMBED_TXTFILES` in `firmware/xiao/src/CMakeLists.txt`, as listed in the `add-web-status` design Context.

## 1. Drive logic

- [ ] 1.1 Create `firmware/xiao/web/protocol.js` per design D1 and `firmware/xiao/test-web/protocol.test.mjs` with its tests from design D6, and add `protocol.js` to `firmware/xiao/include/web_assets.def` and `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao` passes with `PASS  test:web`.
- [ ] 1.2 Create `firmware/xiao/web/drive.js` per design D2 and `firmware/xiao/test-web/drive.test.mjs` with its tests from design D6, and add `drive.js` to `firmware/xiao/include/web_assets.def` and `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao` passes.
- [ ] 1.3 Create `firmware/xiao/web/buttons.js` per design D3 and `firmware/xiao/test-web/buttons.test.mjs` with its tests from design D6, and add `buttons.js` to `firmware/xiao/include/web_assets.def` and `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao` passes.

## 2. Page

- [ ] 2.1 Add the drive markup and STOP bar to `firmware/xiao/web/index.html`, the styles to `firmware/xiao/web/app.css` and the wiring to `firmware/xiao/web/main.js` per design D4, and create `GLOSSARY.md` per design D5; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## HIL checks (user)

With `add-web-status` working. The ATmega has no kinematics yet, so the wheels don't turn; watch the frames instead. Use a laptop joined to the AP, with the browser's developer tools on the `/ws` connection's Messages (Chrome) or Response (Firefox) tab, and the XIAO's serial log:

- Holding each button at speed 300 sends its frame about every 100 ms: Forward `D 300 0 0 0`, Back `D -300 0 0 0`, Strafe left `D 0 -300 0 0`, Strafe right `D 0 300 0 0`, Turn left `D 0 0 -300 0`, Turn right `D 0 0 300 0`; releasing sends one `S`.
- Holding Forward and then also Turn right sends `D 0 0 300 0`; releasing Turn right goes back to `D 300 0 0 0`.
- Moving the slider to 500 while Forward is held changes the frames to `D 500 0 0 0`; reloading the page shows the slider at 300 again.
- While Forward is held, switching to another tab or window sends `S` and the `D` frames stop; so does tapping the settings cog.
- STOP sends `S` (one or two) whether or not a button is held.
- With the UART wires unplugged, the frames still go out but the XIAO sends the ATmega zero drive (roadmap 004 behavior); the error banner shows.
- On an Android phone and an iPhone in portrait: the drive pad and the STOP bar fit without scrolling, the bar clears the home indicator, holding a button does not select text or open a menu, and sliding a finger off a held button or using the home gesture stops driving: the XIAO log shows `web: control timeout` about 0.3 s later.
- A second device sees the drive buttons disabled while the first is connected.
