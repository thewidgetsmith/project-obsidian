# Design

## Context

Requires `add-web-status` (archived first). From it and `add-web-assets`:
- The page files.
- `link.js`. `createLink` returns `send(text)`, which is true only while the
  socket is open, and `state()`, which is `'connecting'`, `'open'`,
  `'closed'` or `'busy'`.
- `main.js`. It has the `$` helper, the `settings` modal created with
  `createModal(root, onOpen)`, an `onState(state)` function and
  `const link = createLink(...)`. Its last line is `link.start()`.
- The "adding a page script" steps and the test file pattern in
  `add-web-status` design Context.

From roadmap 004:
- `/ws` accepts `D <thrust> <strafe> <yaw> <gimbal>`: four decimal integers
  from −1000 to 1000, with no `+` sign and single spaces. It also accepts `S`.
- The server sends `STOP` to the ATmega when the controller has sent nothing
  for 300 ms or its socket closes.
- `PROTOCOL_DRIVE_MIN (-1000)` and `PROTOCOL_DRIVE_MAX 1000` are in
  `firmware/shared/protocol.h`.

Part 3 of 3 of roadmap 005.

## Goals / Non-Goals

**Goals:**
- Input and output are kept apart. `drive.js` takes any mix of axes, and
  buttons are one input. Roadmap 007's joysticks become another input
  without changing `drive.js`.
- Releasing always ends in an `S`. Losing the page (blur, hide, cancel)
  releases.

**Non-Goals:**
- Combining button directions. The last press wins, and 007 combines axes.
- Gimbal input, wheel motion, haptics, and remembering the speed.

## Decisions

### D1. `firmware/xiao/web/protocol.js`

```js
// protocol.js — WebSocket command frames (xiao-web-control command grammar).

/** Largest drive value; PROTOCOL_DRIVE_MAX in firmware/shared/protocol.h. */
export const DRIVE_MAX = 1000;

/** A whole number from -DRIVE_MAX to DRIVE_MAX; 0 for anything not a finite number. */
export function clampAxis(v) {
  if (!Number.isFinite(v)) return 0;
  return Math.max(-DRIVE_MAX, Math.min(DRIVE_MAX, Math.trunc(v))) || 0;
}

/** "D <thrust> <strafe> <yaw> <gimbal>"; missing axes are 0. */
export function driveFrame(axes) {
  return `D ${clampAxis(axes.thrust)} ${clampAxis(axes.strafe)} ${clampAxis(axes.yaw)} ${clampAxis(axes.gimbal)}`;
}

/** The stop command. */
export function stopFrame() {
  return 'S';
}
```

(`|| 0` turns `-0` into `0`.)

### D2. `firmware/xiao/web/drive.js`

```js
// drive.js — the drive state: any mix of axes, sent every 100 ms while non-zero.
import { clampAxis, driveFrame, stopFrame } from './protocol.js';

export const SEND_PERIOD_MS = 100;

function zero() {
  return { thrust: 0, strafe: 0, yaw: 0, gimbal: 0 };
}

/** deps: { send(text), setIntervalFn(fn, ms), clearIntervalFn(id) } */
export function createDrive(deps) {
  let axes = zero();
  let timer = null;

  function tick() {
    deps.send(driveFrame(axes));
  }

  function halt() {
    if (timer !== null) {
      deps.clearIntervalFn(timer);
      timer = null;
    }
    axes = zero();
  }

  function release() {
    if (timer === null) return;
    halt();
    deps.send(stopFrame());
  }

  return {
    /** Drive with any mix of { thrust, strafe, yaw, gimbal }; missing axes are 0, all 0 releases. */
    set(next) {
      const a = {
        thrust: clampAxis(next.thrust),
        strafe: clampAxis(next.strafe),
        yaw: clampAxis(next.yaw),
        gimbal: clampAxis(next.gimbal),
      };
      if (a.thrust === 0 && a.strafe === 0 && a.yaw === 0 && a.gimbal === 0) {
        release();
        return;
      }
      axes = a;
      tick();
      if (timer === null) timer = deps.setIntervalFn(tick, SEND_PERIOD_MS);
    },
    /** Stop sending; one S if it was driving, nothing otherwise. */
    release,
    /** The STOP bar: always sends S and stops sending. */
    stop() {
      halt();
      deps.send(stopFrame());
    },
    active() {
      return timer !== null;
    },
    axes() {
      return { ...axes };
    },
  };
}

/** Calls onRelease when the window loses focus, the page is left, or the tab is hidden. */
export function attachFailsafe(win, doc, onRelease) {
  win.addEventListener('blur', onRelease);
  win.addEventListener('pagehide', onRelease);
  doc.addEventListener('visibilitychange', () => {
    if (doc.visibilityState === 'hidden') onRelease();
  });
}
```

While idle the page sends nothing. The server's 300 ms timeout then sends
one extra `STOP` and logs `web: control timeout`. That is expected and
harmless.

### D3. `firmware/xiao/web/buttons.js`

```js
// buttons.js — six press-and-hold drive buttons; the last pressed button still held wins.

/** Signs follow "Drive axes" in GLOSSARY.md. */
export const BUTTONS = Object.freeze([
  { id: 'fwd', label: 'Forward', axis: 'thrust', sign: 1 },
  { id: 'back', label: 'Back', axis: 'thrust', sign: -1 },
  { id: 'left', label: 'Strafe left', axis: 'strafe', sign: -1 },
  { id: 'right', label: 'Strafe right', axis: 'strafe', sign: 1 },
  { id: 'turnl', label: 'Turn left', axis: 'yaw', sign: -1 },
  { id: 'turnr', label: 'Turn right', axis: 'yaw', sign: 1 },
]);
export const SPEED_DEFAULT = 300;

/** Axes for one button at `speed`; all 0 for an unknown id. */
export function axesFor(id, speed) {
  const a = { thrust: 0, strafe: 0, yaw: 0, gimbal: 0 };
  const b = BUTTONS.find((x) => x.id === id);
  if (b) a[b.axis] = b.sign * speed;
  return a;
}

/** Hold logic over a drive from createDrive; presses are ignored unless enabled() is true. */
export function createButtons(drive, getSpeed, enabled = () => true) {
  let held = [];

  function apply() {
    if (held.length === 0) drive.release();
    else drive.set(axesFor(held[held.length - 1], getSpeed()));
  }

  return {
    press(id) {
      if (!enabled()) return;
      held = held.filter((h) => h !== id);
      held.push(id);
      apply();
    },
    release(id) {
      const before = held.length;
      held = held.filter((h) => h !== id);
      if (held.length !== before) apply();
    },
    releaseAll() {
      const had = held.length > 0;
      held = [];
      if (had) drive.release();
    },
    /** Re-send the held button at the current speed (speed slider moved). */
    refresh() {
      if (held.length > 0) apply();
    },
    held() {
      return [...held];
    },
  };
}

/** Wire one button element: hold on pointerdown; release on pointerup, pointercancel, lostpointercapture. */
export function attachButton(el, id, buttons) {
  el.addEventListener('pointerdown', (e) => {
    e.preventDefault();
    try {
      if (e.pointerId !== undefined) el.setPointerCapture(e.pointerId);
    } catch {
      // capture is best effort
    }
    buttons.press(id);
  });
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
    el.addEventListener(type, () => buttons.release(id));
  }
  el.addEventListener('contextmenu', (e) => e.preventDefault());
}
```

### D4. Page — `index.html`, `app.css`, `main.js`

`index.html`: replace the comment
`<!-- add-web-drive adds the drive controls here -->` with exactly:

```html
  <section id="drive" class="panel drive">
    <div class="pad">
      <button id="drive-turnl" class="hold" type="button" disabled>↺<span>Turn left</span></button>
      <button id="drive-fwd" class="hold" type="button" disabled>▲<span>Forward</span></button>
      <button id="drive-turnr" class="hold" type="button" disabled>↻<span>Turn right</span></button>
      <button id="drive-left" class="hold" type="button" disabled>◀<span>Strafe left</span></button>
      <button id="drive-back" class="hold" type="button" disabled>▼<span>Back</span></button>
      <button id="drive-right" class="hold" type="button" disabled>▶<span>Strafe right</span></button>
    </div>
    <label class="speed">Speed <output id="speed-value">300</output>
      <input id="speed" type="range" min="0" max="1000" step="50" value="300">
    </label>
  </section>
```

Then, between `</main>` and `<div id="settings" …>`:
`<button id="stop" class="stop" type="button">STOP</button>`.

Append to `app.css`:

```css
main { padding-bottom: calc(5rem + env(safe-area-inset-bottom)); }
.drive { margin-top: 1rem; }
.pad { display: grid; grid-template-columns: repeat(3, 1fr); gap: 0.5rem; }
.hold { display: flex; flex-direction: column; align-items: center; justify-content: center;
        min-height: 5rem; font-size: 1.5rem; touch-action: none;
        user-select: none; -webkit-user-select: none; -webkit-touch-callout: none; }
.hold span { font-size: 0.75rem; color: var(--muted); }
.hold:active:not(:disabled) { background: var(--line); }
.speed { display: flex; align-items: center; gap: 0.75rem; margin-top: 1rem; }
.speed input { flex: 1; }
.speed output { min-width: 3rem; font-variant-numeric: tabular-nums; }
.stop { position: fixed; left: 0; right: 0; bottom: 0; width: 100%; min-height: 4rem;
        padding-bottom: env(safe-area-inset-bottom); border: none; border-radius: 0;
        background: var(--bad); color: #fff; font-size: 1.5rem; font-weight: 700; letter-spacing: 0.1em; }
```

`main.js`:
- Add imports:
  `import { createDrive, attachFailsafe } from './drive.js';` and
  `import { BUTTONS, SPEED_DEFAULT, createButtons, attachButton } from './buttons.js';`
- Add, before `$('settings-open')…` (a hoisted function declaration, so the
  settings code can call it):
  ```js
  function releaseDriving() {
    buttons.releaseAll();
    drive.release();
  }
  ```
- The first statement of the settings `onOpen` callback becomes
  `releaseDriving();`.
- At the end of `onState(state)`, add:
  ```js
  for (const b of BUTTONS) $(`drive-${b.id}`).disabled = state !== 'open';
  if (state !== 'open') releaseDriving();
  ```
- After `const link = createLink(...)` and before `link.start()`, add:
  ```js
  const drive = createDrive({
    send: (t) => link.send(t),
    setIntervalFn: (fn, ms) => setInterval(fn, ms),
    clearIntervalFn: (id) => clearInterval(id),
  });
  const buttons = createButtons(drive, () => Number($('speed').value), () => link.state() === 'open');
  for (const b of BUTTONS) attachButton($(`drive-${b.id}`), b.id, buttons);
  $('speed').value = String(SPEED_DEFAULT);
  $('speed-value').textContent = String(SPEED_DEFAULT);
  $('speed').addEventListener('input', () => {
    $('speed-value').textContent = $('speed').value;
    buttons.refresh();
  });
  for (const type of ['pointerdown', 'click']) {
    $('stop').addEventListener(type, () => {
      buttons.releaseAll();
      drive.stop();
    });
  }
  attachFailsafe(window, document, releaseDriving);
  ```
  `link.start()` stays the last line. `onState` runs during it, after
  `drive` and `buttons` exist. STOP listens to both `pointerdown`, for
  speed, and `click`, for keyboards, so one tap can send two `S` frames,
  which does no harm. STOP is never disabled.

### D5. `GLOSSARY.md` (repo root, new)

```markdown
# Glossary

## Drive axes

The four values of a drive command (`DRIVE` on the UART, `D` on the
WebSocket), each from −1000 to 1000, seen from above with the camera at the
front:

| Axis | Positive | Negative |
| --- | --- | --- |
| thrust | forward | backward |
| strafe | right | left |
| yaw | turn right (clockwise) | turn left (counter-clockwise) |
| gimbal | camera tilts up | camera tilts down |

The web page's drive buttons (`firmware/xiao/web/buttons.js`) and the
ATmega's Mecanum kinematics (roadmap 010) follow these signs.
```

### D6. Tests (node:test)

Fakes: `sent = []` with `send: (t) => { sent.push(t); return true; }`;
fake intervals like the fake timers in `add-web-status` (`{ fn, ms, id, cleared }`);
a recording fake drive `{ set(a), release(), calls: [] }`; `EventTarget` and
`Event` are Node globals. To give an event a pointer id:
`Object.defineProperty(e, 'pointerId', { value: 1 })`.

`protocol.test.mjs` (task 1.1):
- `driveFrame formats four integers`: `{ thrust: 500, strafe: 0, yaw: -200, gimbal: 0 }` → `'D 500 0 -200 0'`.
- `driveFrame clamps and truncates`: `{ thrust: 1500, strafe: -1001, yaw: 12.7, gimbal: -0.4 }` → `'D 1000 -1000 12 0'`.
- `driveFrame treats missing and bad values as 0`: `{}` and
  `{ thrust: NaN, strafe: 'x', yaw: null, gimbal: Infinity }` → `'D 0 0 0 0'`.
- `stopFrame`: `'S'`.
- `DRIVE_MAX matches protocol.h`: from `firmware/shared/protocol.h` (read
  like `status.test.mjs` does), `#define PROTOCOL_DRIVE_MAX (\d+)` is
  `DRIVE_MAX` and `#define PROTOCOL_DRIVE_MIN \((-\d+)\)` is `-DRIVE_MAX`.

`drive.test.mjs` (task 1.2):
- `set sends at once and every 100 ms`: `set({ thrust: 300 })` →
  `sent` is `['D 300 0 0 0']`, one interval of 100 ms; firing it twice →
  three equal frames; `active()` true.
- `set accepts combined axes`: `set({ thrust: 400, strafe: -200, yaw: 150 })`
  → last frame `'D 400 -200 150 0'`, and `axes()` deep-equals
  `{ thrust: 400, strafe: -200, yaw: 150, gimbal: 0 }`.
- `set while driving keeps one interval`: `set({ thrust: 300 })`, then
  `set({ yaw: -300 })` → still one interval; last frame `'D 0 0 -300 0'`;
  firing sends `'D 0 0 -300 0'`.
- `release sends one S`: drive, `release()` → last frame `'S'`, interval
  cleared, `active()` false, `axes()` all 0; `release()` again → no new frame.
- `all-zero set releases`: `set({ thrust: 300 })`, then `set({})` → last frame `'S'`, inactive.
- `release while idle sends nothing`: a new drive, `release()` → `sent` empty.
- `stop always sends S`: idle `stop()` → `['S']`; driving `stop()` → last
  `'S'` and interval cleared.
- `failsafe on blur, pagehide and hidden`: `win`, `doc` are `new EventTarget()`,
  with `doc.visibilityState = 'visible'`. Dispatch `blur` → 1 call;
  `pagehide` → 2; `visibilitychange` while visible → 2; set `'hidden'` and
  dispatch again → 3.

`buttons.test.mjs` (task 1.3):
- `axesFor maps each button`: at speed 300, `fwd` → thrust 300; `back` →
  thrust −300; `left` → strafe −300; `right` → strafe 300; `turnl` → yaw −300;
  `turnr` → yaw 300; gimbal always 0; `'nope'` → all 0.
- `button signs follow the drive axes`: forward, strafe right and turn right
  have sign +1 on thrust, strafe and yaw (GLOSSARY.md "Drive axes").
- `press drives`: `press('fwd')` → calls `[['set', { thrust: 300, strafe: 0, yaw: 0, gimbal: 0 }]]`.
- `last press wins and release falls back`: press `fwd`, press `turnr` →
  last call sets yaw 300; release `turnr` → sets thrust 300; release `fwd` →
  `['release']`.
- `releasing an unheld button does nothing`: `release('back')` → no call.
- `releaseAll releases once`: press `fwd` and `back`, `releaseAll()` → one
  `release` call, `held()` empty; `releaseAll()` again → no call.
- `refresh applies a new speed`: press `fwd`, speed becomes 500,
  `refresh()` → sets thrust 500. With nothing held, `refresh()` → no call.
- `press is ignored while disabled`: `enabled` returns false →
  `press('fwd')` → no call, `held()` empty.
- `attachButton wires pointer events`: `el = new EventTarget()` with
  `setPointerCapture(id)` recording `id`. A cancelable `pointerdown` with
  `pointerId` 1 → `press('fwd')`, `defaultPrevented` true, captured `1`.
  Each of `pointerup`, `pointercancel` and `lostpointercapture` →
  `release('fwd')`. A cancelable `contextmenu` → `defaultPrevented` true.
- `attachButton survives a failing capture`: `setPointerCapture` throws →
  `pointerdown` still presses.

## Risks / Trade-offs

- [The wheels don't move before roadmap 010] → HIL watches the WebSocket
  frames in a laptop browser's developer tools and the XIAO log.
- [`blur` fires when a phone's system UI takes focus] → it releases. That is
  the intended failsafe: the driver presses again.
- [Two `S` per STOP tap] → harmless; `S` is idempotent.

## Open Questions

None.
