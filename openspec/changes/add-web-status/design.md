# Design

## Context

Requires `add-web-assets` (archived first). From it:
- The page files in `firmware/xiao/web/` (`index.html`, `app.css`,
  `main.js`, `settings.js`).
- `firmware/xiao/include/web_assets.def` and the `EMBED_TXTFILES` list.
- `test:web`, which needs `test-web/<name>.test.mjs` for each script except
  `main.js`, with at least 90 % line coverage.
- The `web-offline`, `web-assets` and `web-test` rules.

From roadmap 004:
- `/ws` takes one controller at a time. Any other client is closed with
  code 4001, reason `controller busy`.
- The controller gets the status JSON as a text frame every 500 ms (`ctl`
  true). `GET /status` returns the same JSON with `ctl` false.
- Status JSON keys: `v`, `link`, `mv`, `ma`, `flags`, `ctl`, `err`,
  `err_detail`, `ssid`.
- Flag bits are the `PROTOCOL_FLAG_*` values in `firmware/shared/protocol.h`.

Adding a page script means:
1. `firmware/xiao/web/<name>.js`;
2. `firmware/xiao/test-web/<name>.test.mjs`;
3. `WEB_ASSET("/assets/<name>.js", <name>_js, "text/javascript; charset=utf-8")`
   at the end of `web_assets.def`;
4. `../web/<name>.js` at the end of `EMBED_TXTFILES` in
   `firmware/xiao/src/CMakeLists.txt`.

Test files import from `'node:test'` (`test`), `'node:assert/strict'`
(`assert`) and `'../web/<name>.js'`.

Part 2 of 3 of roadmap 005.

## Goals / Non-Goals

**Goals:**
- The WebSocket, reconnect, busy and stale logic fully host-tested with
  fake WebSocket, timer and fetch objects. `main.js` only connects modules
  to the DOM.
- New error codes need one table row and nothing else.

**Non-Goals:**
- Sending commands (only `link.send` exists, for `add-web-drive`).
- Localization; the HUD look.

## Decisions

### D1. `firmware/xiao/web/errors.js`

```js
// errors.js — operator-facing text for the status `err` codes.

/** One row per `err` code. A new code is one more row. */
export const ERROR_MESSAGES = Object.freeze({
  link_down: "The rover's drive controller isn't responding. Check its power and wiring.",
  link_version: "The rover's drive controller has different firmware. Update both boards.",
});
export const UNKNOWN_ERROR = 'The rover reported an internal error.';

/** Message for an `err` code: '' for no error, UNKNOWN_ERROR for a code not in the table. */
export function messageFor(code) {
  if (!code) return '';
  return Object.hasOwn(ERROR_MESSAGES, code) ? ERROR_MESSAGES[code] : UNKNOWN_ERROR;
}

/**
 * Returns report(code, detail). It calls log('[obsidian]', code, detail)
 * once each time the code changes to a non-empty value.
 */
export function createErrorLog(log) {
  let last = '';
  return function report(code, detail) {
    const c = code || '';
    if (c !== '' && c !== last) log('[obsidian]', c, detail);
    last = c;
  };
}
```

### D2. `firmware/xiao/web/reconnect.js`

```js
// reconnect.js — WebSocket reconnect backoff.

export const RECONNECT_DELAYS_MS = Object.freeze([500, 1000, 2000, 4000]);

/** Delay before reconnect attempt `attempt` (0 = first); the last delay repeats. */
export function reconnectDelay(attempt) {
  const n = Number.isInteger(attempt) && attempt > 0 ? attempt : 0;
  return RECONNECT_DELAYS_MS[Math.min(n, RECONNECT_DELAYS_MS.length - 1)];
}
```

### D3. `firmware/xiao/web/status.js`

```js
// status.js — turns the status JSON into what the status panel shows.
import { messageFor } from './errors.js';

export const API_VERSION = 1;
export const STALE_MS = 1500;
export const NO_VALUE = '—';
export const VERSION_MISMATCH =
  "Page and firmware don't match. Reload the page; if this stays, update the rover's firmware.";

/** Telemetry flag bits; `name` is the PROTOCOL_FLAG_<name> macro in firmware/shared/protocol.h. */
export const FLAGS = Object.freeze([
  { name: 'MOTORS_ENABLED', bit: 0x01, label: 'Motors enabled', fault: false },
  { name: 'LINK_TIMEOUT', bit: 0x02, label: 'Link timeout', fault: true },
  { name: 'OVERVOLTAGE', bit: 0x04, label: 'Overvoltage', fault: true },
  { name: 'UNDERVOLTAGE', bit: 0x08, label: 'Undervoltage', fault: true },
  { name: 'OVERCURRENT', bit: 0x10, label: 'Overcurrent', fault: true },
]);

/** Millivolts as "7.41 V"; NO_VALUE when not a number. */
export function formatVolts(mv) {
  return Number.isFinite(mv) ? `${(mv / 1000).toFixed(2)} V` : NO_VALUE;
}

/** Milliamps as "0.35 A"; NO_VALUE when not a number. */
export function formatAmps(ma) {
  return Number.isFinite(ma) ? `${(ma / 1000).toFixed(2)} A` : NO_VALUE;
}

/** The FLAGS entries whose bit is set; [] when flags is not an integer. */
export function decodeFlags(flags) {
  if (!Number.isInteger(flags)) return [];
  return FLAGS.filter((f) => (flags & f.bit) !== 0);
}

/** A status object from JSON text, or null when it is not a JSON object. */
export function parseStatus(text) {
  try {
    const s = JSON.parse(text);
    return s !== null && typeof s === 'object' && !Array.isArray(s) ? s : null;
  } catch {
    return null;
  }
}

/** What the panel shows for one status object. */
export function viewStatus(s) {
  return {
    versionOk: s.v === API_VERSION,
    linkUp: s.link === true,
    link: s.link === true ? 'Up' : 'Down',
    volts: formatVolts(s.mv),
    amps: formatAmps(s.ma),
    controller: s.ctl === true ? 'You' : 'Not you',
    flags: decodeFlags(s.flags),
    err: typeof s.err === 'string' ? s.err : '',
    errDetail: typeof s.err_detail === 'string' ? s.err_detail : '',
    message: messageFor(typeof s.err === 'string' ? s.err : ''),
  };
}

/** True when no status arrived yet (lastMs null) or the last one is STALE_MS or older. */
export function isStale(lastMs, nowMs) {
  return lastMs === null || nowMs - lastMs >= STALE_MS;
}
```

### D4. `firmware/xiao/web/link.js`

```js
// link.js — the WebSocket to the rover, reconnect, and /status polling while busy.
import { reconnectDelay } from './reconnect.js';
import { parseStatus } from './status.js';

export const BUSY_CLOSE_CODE = 4001;
export const POLL_MS = 1000;
export const CONNECTION_LABELS = Object.freeze({
  connecting: 'Connecting…',
  open: 'Connected',
  closed: 'Reconnecting…',
  busy: 'Watching',
});

/**
 * deps: { WebSocketCtor, fetchFn, setTimeoutFn, clearTimeoutFn,
 *         url, statusUrl, onState(state), onStatus(statusObject) }
 * States: 'connecting', 'open', 'closed' (reconnect pending), 'busy'.
 */
export function createLink(deps) {
  let ws = null;
  let attempt = 0;
  let timer = null;
  let state = null;
  let stopped = false;

  function setState(s) {
    if (s !== state) {
      state = s;
      deps.onState(s);
    }
  }

  function clearTimer() {
    if (timer !== null) {
      deps.clearTimeoutFn(timer);
      timer = null;
    }
  }

  async function pollOnce() {
    timer = null;
    try {
      const r = await deps.fetchFn(deps.statusUrl, { cache: 'no-store' });
      const s = parseStatus(await r.text());
      if (s !== null && state === 'busy') deps.onStatus(s);
    } catch {
      // keep polling
    }
    if (state === 'busy' && !stopped) timer = deps.setTimeoutFn(pollOnce, POLL_MS);
  }

  function connect() {
    clearTimer();
    setState('connecting');
    const sock = new deps.WebSocketCtor(deps.url);
    ws = sock;
    sock.onopen = () => {
      if (ws !== sock) return;
      attempt = 0;
      setState('open');
    };
    sock.onmessage = (e) => {
      if (ws !== sock) return;
      const s = parseStatus(e.data);
      if (s !== null) deps.onStatus(s);
    };
    sock.onclose = (e) => {
      if (ws !== sock) return;
      ws = null;
      if (stopped) return;
      if (e.code === BUSY_CLOSE_CODE) {
        setState('busy');
        pollOnce();
        return;
      }
      setState('closed');
      timer = deps.setTimeoutFn(connect, reconnectDelay(attempt));
      attempt += 1;
    };
  }

  return {
    start() {
      stopped = false;
      connect();
    },
    /** Retry the WebSocket while busy; does nothing in other states. */
    takeOver() {
      if (state === 'busy') connect();
    },
    /** Send a text frame; false unless the socket is open. */
    send(text) {
      if (ws === null || state !== 'open') return false;
      ws.send(text);
      return true;
    },
    state() {
      return state;
    },
    stop() {
      stopped = true;
      clearTimer();
      if (ws !== null) {
        const s = ws;
        ws = null;
        s.close();
      }
      setState('closed');
    },
  };
}
```

There is no `onerror` handler: a failed socket always gets `onclose` too.

### D5. Page — `index.html`, `app.css`, `main.js`

`index.html`:
- In `<header class="bar">`, between `<h1>` and the cog button:
  `<span id="conn" class="conn" data-state="connecting">Connecting…</span>`.
- Replace the comment in `<main id="main">` with exactly:

```html
  <div id="banner-error" class="banner bad" hidden></div>
  <div id="banner-version" class="banner warn" hidden></div>
  <div id="banner-busy" class="banner warn" hidden>
    <span>Another device is driving the rover.</span>
    <button id="takeover" type="button">Take over when free</button>
  </div>
  <section id="status" class="panel stale">
    <dl>
      <dt>Link</dt><dd id="st-link">—</dd>
      <dt>Battery</dt><dd><span id="st-volts">—</span> · <span id="st-amps">—</span></dd>
      <dt>Controller</dt><dd id="st-ctl">—</dd>
    </dl>
    <div id="st-flags" class="badges"></div>
    <p id="st-stale" class="hint">Status stale</p>
  </section>
  <!-- add-web-drive adds the drive controls here -->
```

Append to `app.css`:

```css
.conn { margin-left: auto; margin-right: 0.5rem; font-size: 0.875rem; color: var(--muted); }
.conn[data-state="open"] { color: var(--ok); }
.conn[data-state="busy"] { color: var(--warn); }
.banner { margin: 0 0 1rem; padding: 0.75rem 1rem; border-radius: 0.5rem; }
.banner.bad { background: #3a1c1c; color: #ffb4b4; }
.banner.warn { display: flex; flex-wrap: wrap; align-items: center; gap: 0.5rem;
               background: #3a2f14; color: #ffd98a; }
.banner[hidden] { display: none; }
.panel { padding: 1rem; border-radius: 0.75rem; background: var(--panel); }
.panel dl { display: grid; grid-template-columns: auto 1fr; gap: 0.25rem 1rem; margin: 0; }
.panel dt { color: var(--muted); }
.panel dd { margin: 0; font-variant-numeric: tabular-nums; }
.panel.stale dd, .panel.stale .badges { opacity: 0.4; }
.badges { display: flex; flex-wrap: wrap; gap: 0.5rem; margin-top: 0.75rem; }
.badge { padding: 0.125rem 0.5rem; border-radius: 1rem; font-size: 0.875rem; background: #2c2c2e; }
.badge.fault { background: var(--warn); color: #111; }
```

`main.js`: keep everything from `add-web-assets`. Add imports and append:

```js
import { createErrorLog } from './errors.js';
import { API_VERSION, VERSION_MISMATCH, viewStatus, isStale } from './status.js';
import { createLink, CONNECTION_LABELS } from './link.js';

const reportError = createErrorLog((...a) => console.error(...a));
const reportVersion = createErrorLog((...a) => console.error(...a));
let lastStatusMs = null;

function showStale() {
  const stale = isStale(lastStatusMs, Date.now());
  $('status').classList.toggle('stale', stale);
  $('st-stale').hidden = !stale;
}

function render(s) {
  lastStatusMs = Date.now();
  const v = viewStatus(s);
  $('st-link').textContent = v.link;
  $('st-volts').textContent = v.volts;
  $('st-amps').textContent = v.amps;
  $('st-ctl').textContent = v.controller;
  $('st-flags').replaceChildren(...v.flags.map((f) => {
    const b = document.createElement('span');
    b.className = f.fault ? 'badge fault' : 'badge';
    b.textContent = f.label;
    return b;
  }));
  $('banner-error').textContent = v.message;
  $('banner-error').hidden = v.message === '';
  reportError(v.err, v.errDetail);
  $('banner-version').textContent = VERSION_MISMATCH;
  $('banner-version').hidden = v.versionOk;
  reportVersion(v.versionOk ? '' : 'api_version', `status v${s.v}, page v${API_VERSION}`);
  showStale();
}

function onState(state) {
  $('conn').textContent = CONNECTION_LABELS[state];
  $('conn').dataset.state = state;
  $('banner-busy').hidden = state !== 'busy';
}

const link = createLink({
  WebSocketCtor: WebSocket,
  fetchFn: (u, o) => fetch(u, o),
  setTimeoutFn: (fn, ms) => setTimeout(fn, ms),
  clearTimeoutFn: (id) => clearTimeout(id),
  url: `ws://${location.host}/ws`,
  statusUrl: '/status',
  onState,
  onStatus: render,
});

$('takeover').addEventListener('click', () => link.takeOver());
setInterval(showStale, 250);
link.start();
```

### D6. Tests (node:test)

Common fakes (each test file defines what it needs):
- **Fake timers:** `setTimeoutFn(fn, ms)` pushes `{ fn, ms, id, cleared: false }`
  and returns `id`; `clearTimeoutFn(id)` marks it cleared; a helper
  `fire(t)` runs `t.fn()`.
- **`FakeWs`:** `constructor(url)` stores `url`, `sent = []`,
  `closed = false`, and pushes itself to `FakeWs.all`. It has `send(t)` and
  `close()`.
- **Fake fetch:** a function that records `(url, options)` and resolves to
  `{ text: async () => body }`, or rejects.
- **Waiting on `pollOnce`:** `await new Promise((r) => setImmediate(r))`.

| Task | File | Tests |
| --- | --- | --- |
| 1.1 | `test-web/errors.test.mjs` | see below |
| 1.2 | `test-web/reconnect.test.mjs` | see below |
| 1.3 | `test-web/status.test.mjs` | see below |
| 2.1 | `test-web/link.test.mjs` | see below |

`errors.test.mjs`:
- `messageFor maps known codes`: `link_down` and `link_version` → their
  `ERROR_MESSAGES` text; each mentions "drive controller".
- `messageFor without an error`: `''`, `undefined` and `null` → `''`.
- `messageFor unknown code`: `'motor_fault'` and `'toString'` → `UNKNOWN_ERROR`.
- `error log writes once per change`: with a recording `log`:
  `report('link_down','a')` twice → one call `['[obsidian]','link_down','a']`;
  `report('link_version','b')` → a second call; `report('', '')` → no call;
  `report('link_down','c')` → a third call.

`reconnect.test.mjs`:
- `reconnect delays back off`: attempts 0, 1, 2, 3, 4 and 50 → 500, 1000,
  2000, 4000, 4000, 4000.
- `reconnect delay for bad input`: −1, 1.5, `undefined` → 500.

`status.test.mjs`:
- `formatVolts and formatAmps`: 7412 → `'7.41 V'`; 350 → `'0.35 A'`;
  −20 → `'-0.02 A'`; `null` → `NO_VALUE` for both.
- `decodeFlags`: 0 → `[]`; 0x01 → labels `['Motors enabled']`; 0x1E → the
  four fault flags in `FLAGS` order, each `fault: true`; `null` → `[]`.
- `FLAGS match protocol.h`: read `firmware/shared/protocol.h` with
  `readFileSync(new URL('../../shared/protocol.h', import.meta.url), 'utf8')`.
  Every `#define PROTOCOL_FLAG_(\w+) (0x[0-9A-Fa-f]+)` must have a `FLAGS`
  entry with that `name` and `bit`, and every `FLAGS` entry must appear in
  the header.
- `parseStatus`: `'{"v":1}'` → `{ v: 1 }`; `'['`, `'[]'`, `'null'` and `'5'` → `null`.
- `viewStatus link up`: the add-web-assets "SSID included" status
  (`v` 1, link true, 7412, 350, flags 0, `ctl` false, `err` '', ssid) →
  `{ versionOk: true, linkUp: true, link: 'Up', volts: '7.41 V', amps: '0.35 A', controller: 'Not you', flags: [], err: '', errDetail: '', message: '' }`.
- `viewStatus link down`: `v` 1, link false, `mv`/`ma`/`flags` null,
  `ctl` true, `err` `link_down`, `err_detail` `'no reply from motor controller since boot'`
  → link `'Down'`, volts and amps `NO_VALUE`, controller `'You'`, message
  `ERROR_MESSAGES.link_down`, `errDetail` as given.
- `viewStatus version mismatch`: `v` 2 → `versionOk` false. `{}` →
  `versionOk` false, `err` `''`, `message` `''`.
- `isStale`: `(null, 0)` true; `(1000, 2499)` false; `(1000, 2500)` true.

`link.test.mjs` (with `url: 'ws://rover/ws'`, `statusUrl: '/status'`,
recording `onState` and `onStatus`):
- `start connects`: one `FakeWs` with url `'ws://rover/ws'`; states `['connecting']`.
- `open reports open`: `onopen()` → states `['connecting','open']`; `state()` is `'open'`.
- `messages become status objects`: `onmessage({ data: '{"v":1}' })` → one
  `onStatus({ v: 1 })`; `onmessage({ data: '{' })` → no more calls.
- `close reconnects with backoff`: close with code 1006 five times, firing
  the reconnect timer after each → timer delays 500, 1000, 2000, 4000,
  4000, with state `'closed'` after each close and a new `FakeWs` after each
  fire. Then `onopen()`, close again → 500.
- `busy close polls status`: close with code 4001 → state `'busy'`, no
  reconnect timer; fetch called with `('/status', { cache: 'no-store' })`;
  after the wait, `onStatus` got the parsed body and one timer with
  `POLL_MS` is pending; firing it fetches again.
- `poll failure keeps polling`: as above with a rejecting fetch → no
  `onStatus`, and a `POLL_MS` timer is still scheduled.
- `takeOver reconnects from busy only`: when busy → `takeOver()` clears the
  pending poll timer, makes a new `FakeWs` and the state becomes
  `'connecting'`; when open → `takeOver()` makes no socket.
- `send only while open`: before open → false; after open → true and
  `sent` is `['S']`; after a close → false.
- `stop closes without reconnecting`: open, `stop()` → the socket's `closed`
  is true, state `'closed'`, no timer; calling the old socket's `onclose`
  afterwards schedules nothing.
- `old socket events are ignored`: after a 1006 close and a fire (new
  socket), calling the first socket's `onopen` and `onmessage` changes no
  state and calls no `onStatus`.
- `connection labels`: `CONNECTION_LABELS` has `connecting`, `open`, `closed`
  and `busy`.

## Risks / Trade-offs

- [Only the controller gets status pushes] → the busy device polls
  `/status` once a second. That is fine for a few watchers.
- [Flag labels are copied from `protocol.h` meanings] → the "FLAGS match
  protocol.h" test fails when the header gains or changes a flag.
- [`Object.hasOwn` needs Safari 15.4+] → within the iOS 16+ target.

## Open Questions

None.
