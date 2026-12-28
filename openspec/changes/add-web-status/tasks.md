# Tasks

Each new script also gets its `WEB_ASSET` line at the end of `firmware/xiao/include/web_assets.def` and its `../web/<name>.js` entry at the end of `EMBED_TXTFILES` in `firmware/xiao/src/CMakeLists.txt`, as listed in design Context.

## 1. Status logic

- [ ] 1.1 Create `firmware/xiao/web/errors.js` per design D1 and `firmware/xiao/test-web/errors.test.mjs` with its tests from design D6, and add `errors.js` to `firmware/xiao/include/web_assets.def` and `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao` passes with `PASS  test:web`.
- [ ] 1.2 Create `firmware/xiao/web/reconnect.js` per design D2 and `firmware/xiao/test-web/reconnect.test.mjs` with its tests from design D6, and add `reconnect.js` to `firmware/xiao/include/web_assets.def` and `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao` passes.
- [ ] 1.3 Create `firmware/xiao/web/status.js` per design D3 and `firmware/xiao/test-web/status.test.mjs` with its tests from design D6, and add `status.js` to `firmware/xiao/include/web_assets.def` and `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao` passes.

## 2. Link

- [ ] 2.1 Create `firmware/xiao/web/link.js` per design D4 and `firmware/xiao/test-web/link.test.mjs` with its tests from design D6, and add `link.js` to `firmware/xiao/include/web_assets.def` and `firmware/xiao/src/CMakeLists.txt`; verify `tools/run-checks.sh xiao` passes.

## 3. Page

- [ ] 3.1 Add the status markup to `firmware/xiao/web/index.html`, the styles to `firmware/xiao/web/app.css` and the wiring to `firmware/xiao/web/main.js` per design D5; verify `tools/run-checks.sh xiao --all-files` prints `VERIFY PASS`.

## HIL checks (user)

With `add-web-assets` working and a phone or laptop joined to the AP:

- With the ATmega running, the header shows `Connected` within about 2 s, the panel shows `Up`, live battery volts and amps, controller `You`, and `Motors enabled` when the ATmega reports it.
- Unplugging the UART wires shows the red banner "The rover's drive controller isn't responding. Check its power and wiring." and, in a laptop browser console, one `[obsidian] link_down motor controller silent for … ms` line; replugging clears the banner.
- Resetting the XIAO shows `Reconnecting…` and the panel dims with "Status stale"; once the XIAO is back the header returns to `Connected` without reloading.
- A second phone opening the page shows "Another device is driving the rover." with a live panel (controller `Not you`); after the first phone closes its page, Take over when free on the second phone gives `Connected` and controller `You`.
- A captive-portal window on each phone shows the same live status.
