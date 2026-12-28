# Design

## Context

Requires all five roadmap 004 changes (archived first). From them:
- `wifi_mgr`, whose `wifi_mgr_init()` formats the SSID into the file-static
  `char g_ssid[33]`.
- `web_status_t` and `web_status_format()`, and `web_server`'s
  `publish_snapshot()`.
- The adapter `firmware/xiao/src/web_server_idf.cpp`. It serves the embedded
  `index.html` at `/` through `index_html_start`/`index_html_end`, serves
  `/status` and `/ws`, and registers the captive portal's `redirect_404`
  handler.
- The network mock (`mock_net`, reset in `setUp()`, MAC `34:85:18:00:A1:B2`,
  so the SSID is `obsidian-A1B2`).
- `CONFIG_WIFI_AP_IP_STR` (`"192.168.4.1"`).

Tools: `tools/run-checks.sh` (helpers `run_tool`, `run_logged`, `report`,
`skip`, `has_board`) and `tools/check-conventions.py` (helpers `report`,
`ROOT`, `FW`).

The dev container has Node 22 at `/usr/local/bin/node`, which provides
`node:test` and the `--test-coverage-*` flags. `run_tool node` uses whatever
`node` is first on `PATH`; every Node from 22.8 on works. No npm packages, no
`package.json`. Node detects ES module syntax in `.js` files by itself.

Part 1 of 3 of roadmap 005. `add-web-status` and `add-web-drive` add page
modules using the pattern set here.

## Goals / Non-Goals

**Goals:**
- Every page script except `main.js` is unit-tested on the host with at least
  90 % line coverage. Nothing from `firmware/xiao/test-web/` reaches the
  firmware.
- One table lists every served file. Adding a page file means one line in
  `web_assets.def` plus one `EMBED_TXTFILES` line, and a rule checks that
  the two agree with the folder.
- The page works with no internet and no build step.

**Non-Goals:**
- gzip, a filesystem partition, a JavaScript formatter or linter (no new
  packages), browser automation (browser behavior is HIL).
- Detecting the captive-portal window: the settings dialog is always one tap
  away instead.

## Decisions

### D1. `test:web` step — `tools/run-checks.sh`

Next to `ATMEGA_RAM_MAX`, add `WEB_COVERAGE_MIN=90`. After `test_board`, add:

```bash
# web_tests — syntax-check the page scripts, run their node:test tests with
# coverage, and fail if any script except main.js is below WEB_COVERAGE_MIN %
# of lines.
web_tests() {
    local f st raw="$LOG_DIR/test-web-tap.txt"
    for f in firmware/xiao/web/*.js; do
        run_tool node --check "$f" || return 1
    done
    run_tool node --test --test-reporter=tap --experimental-test-coverage \
        --test-coverage-include='firmware/xiao/web/*.js' \
        --test-coverage-exclude='firmware/xiao/web/main.js' \
        'firmware/xiao/test-web/*.test.mjs' >"$raw" 2>&1
    st=$?
    cat "$raw"
    awk -F'|' -v min="$WEB_COVERAGE_MIN" '
        /^# +[^ |]+\.js +\|/ {
            f = $1; sub(/^# +/, "", f); sub(/ +$/, "", f)
            if ($2 + 0 < min) {
                printf "coverage: %s has %.2f%% of lines covered, needs %d%%\n", f, $2, min
                bad = 1
            }
        }
        END { exit bad }' "$raw" || st=1
    return "$st"
}

test_web() {
    local log="$LOG_DIR/test-web.log" t0=$SECONDS st result
    if ! compgen -G 'firmware/xiao/test-web/*.test.mjs' >/dev/null; then
        skip "test:web" "no firmware/xiao/test-web/*.test.mjs"
        return
    fi
    run_logged "$log" web_tests
    st=$?
    result=$(grep -oE '^# (pass|fail) [0-9]+' "$log" | sed 's/^# //' | paste -sd ' ' -)
    report "test:web" "$st" "$log" "${result:-node:test}, $((SECONDS - t0))s" \
        '^not ok|^coverage:|# Error:|SyntaxError|Error:'
}
```

In the `if want test; then` block, after the xiao `test_board` line:
`has_board xiao && test_web`. Example success line:
`PASS  test:web       pass 12 fail 0, 1s`. Until this change's task 4.1
adds the first test file, the step prints
`SKIP  test:web       no firmware/xiao/test-web/*.test.mjs`.

### D2. Web file rules — `tools/check-conventions.py`

Add to the module docstring's rule list:

```
  web-offline    XIAO web/: no http(s):// URL except the rover's own
                 (192.168.4.1, obsidian.local) — the AP has no internet
  web-assets     XIAO web/: each file has one web_assets.def line and one
                 EMBED_TXTFILES entry; nothing from test-web/ is embedded
  web-test       XIAO web/: each *.js except main.js has test-web/<name>.test.mjs
```

Constants after `FW`:

```python
WEB = FW / "xiao" / "web"
TEST_WEB = FW / "xiao" / "test-web"
ASSET_DEF = FW / "xiao" / "include" / "web_assets.def"
XIAO_CMAKE = FW / "xiao" / "src" / "CMakeLists.txt"
OFFLINE_URL = re.compile(r"https?://(?!(?:192\.168\.4\.1|obsidian\.local)(?![\w.-]))")
ASSET_LINE = re.compile(r'^WEB_ASSET\("([^"]*)",\s*(\w+),\s*"[^"]*"\)')
EMBED_ENTRY = re.compile(r"\.\./web/([\w.-]+)")
```

New function `check_web()`, which returns the number of files it read.
`web_files` is the sorted list of regular files directly in `WEB`.
1. **web-offline.** For each line of each file in `web_files` (read as
   UTF-8, comments included) that matches `OFFLINE_URL`: report
   `web-offline` "external URL — the rover's network has no internet; put
   the file in firmware/xiao/web/".
2. **web-assets.**
   - Read `ASSET_DEF` lines matching `ASSET_LINE` as (path, symbol, line
     number). Read `XIAO_CMAKE` lines, collecting `EMBED_ENTRY` names with
     their line numbers.
   - Any `XIAO_CMAKE` line containing `test-web`: report "test files must
     never be embedded".
   - For each file `f` in `web_files`: `sym = re.sub(r"[.-]", "_", f.name)`;
     `want = "/" if f.name == "index.html" else "/assets/" + f.name`.
     - No `ASSET_DEF` entry has `sym`: report at `f`, line 1, "not in
       web_assets.def — add WEB_ASSET(\"<want>\", <sym>, \"<content type>\")".
     - An entry has `sym` but its path is not `want`: report at that
       `ASSET_DEF` line, "path for <name> must be <want>".
     - `f.name` is not an embedded name: report at `XIAO_CMAKE`, line 1,
       "<name> is not embedded — add ../web/<name> to EMBED_TXTFILES".
   - For each `ASSET_DEF` entry whose symbol matches no file, and each
     embedded name with no file: report at its line "no such file
     firmware/xiao/web/… — remove the line".
   - If `ASSET_DEF` does not exist, the checks that read it are skipped. The
     `XIAO_CMAKE` checks still run.
3. **web-test.** For each `f` in `web_files` with suffix `.js` and name other
   than `main.js`: if `TEST_WEB / (f.stem + ".test.mjs")` does not exist,
   report at `f`, line 1, "needs firmware/xiao/test-web/<stem>.test.mjs".

`main()`: when `"xiao" in boards` and `WEB.is_dir()`, call `check_web()` and
add its count to `files`.

### D3. SSID accessor — `firmware/xiao/include/wifi_mgr.h`, `src/wifi_mgr.cpp`

```cpp
/**
 * @brief The access point's SSID.
 * @return The SSID set by the last successful wifi_mgr_init(); "" before it,
 *         or when the last wifi_mgr_init() failed.
 */
const char* wifi_mgr_ssid();
```

`wifi_mgr_init()` sets `g_ssid[0] = '\0'` as part of resetting its state,
and again before each `return false`. `wifi_mgr_ssid()` returns `g_ssid`.

### D4. `ssid` in the status — `firmware/xiao/include/web_status.h`, `src/web_status.cpp`, `include/config.h`

Last field of `web_status_t`: `const char* ssid;  ///< AP SSID; nullptr formats as ""`.
The `snprintf` format becomes exactly:

```
{"v":%d,"link":%s,"mv":%s,"ma":%s,"flags":%s,"ctl":%s,"err":"%s","err_detail":"%s","ssid":"%s"}
```

The last argument is `s->ssid != nullptr ? s->ssid : ""`. No escaping is
needed: the SSID is `obsidian-` plus hex digits. `v` stays 1, because a field
was added and none removed. In `config.h`:
`#define CONFIG_WEB_STATUS_BUF_SIZE 256  ///< Bytes for one status JSON`
(was 192; the longest status is under 200 bytes).

### D5. Snapshot SSID — `firmware/xiao/src/web_server.cpp`

`#include "wifi_mgr.h"`. `publish_snapshot()` sets `local.ssid = wifi_mgr_ssid();`.
That pointer is to `wifi_mgr`'s static buffer, which changes only in
`wifi_mgr_init()`, before the server starts, so sharing it across tasks is
safe.

### D6. Asset table — `firmware/xiao/include/web_assets.def`, `web_assets.h`, `src/web_assets.cpp`

`web_assets.def` (an X-macro list, so it has no include guard; the `.def`
extension keeps it out of the header rules). Task 3.1 creates it with only
the first entry; tasks 4.1 and 4.2 each add their lines:

```cpp
// web_assets.def — every file served from firmware/xiao/web/, one line each:
//   WEB_ASSET(url_path, symbol, content_type)
// symbol is the file name with '.' and '-' replaced by '_' (the stem of the
// _binary_<symbol>_start/_end symbols from EMBED_TXTFILES). url_path is "/"
// for index.html and "/assets/<file name>" for every other file. Keep in step
// with EMBED_TXTFILES in firmware/xiao/src/CMakeLists.txt; the web-assets
// rule in tools/check-conventions.py checks both.
WEB_ASSET("/", index_html, "text/html; charset=utf-8")
WEB_ASSET("/assets/settings.js", settings_js, "text/javascript; charset=utf-8")
WEB_ASSET("/assets/app.css", app_css, "text/css; charset=utf-8")
WEB_ASSET("/assets/main.js", main_js, "text/javascript; charset=utf-8")
```

`web_assets.h` (`#ifndef WEB_ASSETS_H`, includes `<stddef.h>`):

```cpp
struct web_asset_t {
    const char* path;          ///< URL path: "/" or "/assets/<file>"
    const char* content_type;  ///< Content-Type header value
};

size_t             web_assets_count();             // entries in web_assets.def
int                web_assets_find(const char* uri);  // index, or -1
const web_asset_t* web_assets_get(int index);      // nullptr when out of range
```

`web_assets.cpp`:

```cpp
static const web_asset_t k_assets[] = {
#define WEB_ASSET(path, sym, type) {path, type},
#include "web_assets.def"
#undef WEB_ASSET
};
static const size_t k_count = sizeof(k_assets) / sizeof(k_assets[0]);
```

- `web_assets_find(uri)`: -1 for `nullptr`. Otherwise
  `n = strcspn(uri, "?#")`, and return the first index whose `path` has
  length `n` and equals the first `n` characters of `uri`; else -1.
- `web_assets_get(i)`: `nullptr` unless `0 <= i < k_count`.

Append `+<web_assets.cpp>` to `build_src_filter`.

### D7. Serving — `firmware/xiao/src/web_server_idf.cpp`, `src/CMakeLists.txt`

Replace the `index_html_start`/`index_html_end` declarations and the `GET /`
handler with this code, inside the existing `#ifdef ESP_PLATFORM`:

```cpp
#include "web_assets.h"

#define WEB_ASSET(path, sym, type)                                \
    extern const char sym##_start[] asm("_binary_" #sym "_start"); \
    extern const char sym##_end[] asm("_binary_" #sym "_end");
#include "web_assets.def"
#undef WEB_ASSET

struct web_blob_t {
    const char* start;
    const char* end;
};

static const web_blob_t k_blobs[] = {
#define WEB_ASSET(path, sym, type) {sym##_start, sym##_end},
#include "web_assets.def"
#undef WEB_ASSET
};

static esp_err_t asset_handler(httpd_req_t* req) {
    const int i = web_assets_find(req->uri);
    const web_asset_t* a = web_assets_get(i);
    if (a == nullptr || static_cast<size_t>(i) >= sizeof(k_blobs) / sizeof(k_blobs[0])) {
        // Sent directly: httpd_resp_send_err does not run the captive portal's 404 handler.
        return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not found");
    }
    httpd_resp_set_type(req, a->content_type);
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    // EMBED_TXTFILES adds a trailing NUL: do not send it.
    return httpd_resp_send(req, k_blobs[i].start, k_blobs[i].end - k_blobs[i].start - 1);
}
```

In `web_server_idf_start`, before `httpd_start`, set
`cfg.uri_match_fn = httpd_uri_match_wildcard;`. Patterns without `*` still
match exactly, and the server strips `?query` before matching. Register two
GET handlers that both use `asset_handler`: `"/"` (replacing the old page
handler) and `"/assets/*"`. With `/status` and `/ws` that makes 4 handlers,
within `max_uri_handlers = 8`. If the ESP-IDF 6.1 names differ, ask the
researcher (`httpd_uri_match_wildcard`, `httpd_resp_send_err`); don't guess.

`src/CMakeLists.txt`: `EMBED_TXTFILES` lists one file per line, in
`web_assets.def` order, each as `../web/<name>`.

### D8. Page files — `firmware/xiao/web/`

**`index.html`** (task 4.2), exactly. The SVG has no `xmlns`, which inline
SVG in HTML does not need; that keeps `web-offline` quiet.

```html
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="color-scheme" content="dark">
<title>Obsidian rover</title>
<link rel="stylesheet" href="/assets/app.css">
<script type="module" src="/assets/main.js"></script>
</head>
<body>
<header class="bar">
  <h1>Obsidian</h1>
  <button id="settings-open" class="icon" type="button" aria-label="Settings">
    <svg viewBox="0 0 24 24" width="28" height="28" aria-hidden="true">
      <g fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round">
        <circle cx="12" cy="12" r="3"/>
        <circle cx="12" cy="12" r="7"/>
        <path d="M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9 7 7M17 17l2.1 2.1M4.9 19.1 7 17M17 7l2.1-2.1"/>
      </g>
    </svg>
  </button>
</header>
<main id="main">
  <!-- add-web-status adds the status panel here; add-web-drive adds the drive controls -->
</main>
<div id="settings" class="modal" hidden>
  <div class="dialog" role="dialog" aria-modal="true" aria-labelledby="settings-title">
    <div class="dialog-head">
      <h2 id="settings-title">Settings</h2>
      <button id="settings-close" class="icon" type="button" aria-label="Close">×</button>
    </div>
    <p id="settings-message"></p>
    <input id="settings-address" type="text" readonly>
    <div class="row">
      <button id="settings-copy" type="button">Copy</button>
      <button id="settings-browser" type="button">Open in browser</button>
    </div>
    <p id="settings-result" class="hint" aria-live="polite"></p>
  </div>
</div>
</body>
</html>
```

**`app.css`** (task 4.2), exactly:

```css
:root { --bg: #111; --panel: #1c1c1e; --line: #3a3a3c; --fg: #eee; --muted: #999;
        --ok: #40b060; --warn: #e0a030; --bad: #e05050; }
* { box-sizing: border-box; }
html, body { margin: 0; height: 100%; }
body { background: var(--bg); color: var(--fg);
       font: 16px/1.4 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
       -webkit-tap-highlight-color: transparent; }
.bar { display: flex; align-items: center; justify-content: space-between;
       padding: max(0.5rem, env(safe-area-inset-top)) 1rem 0.5rem; background: var(--panel); }
.bar h1 { margin: 0; font-size: 1.25rem; }
button { font: inherit; color: var(--fg); background: #2c2c2e; border: 1px solid var(--line);
         border-radius: 0.5rem; min-height: 3rem; padding: 0 1rem; touch-action: manipulation; }
button:disabled { opacity: 0.4; }
button.icon { min-width: 3rem; padding: 0; background: transparent; border: none;
              font-size: 1.75rem; line-height: 1; }
main { padding: 1rem; }
.modal { position: fixed; inset: 0; display: flex; align-items: flex-start; justify-content: center;
         padding: 1rem; background: rgba(0, 0, 0, 0.6); }
.modal[hidden] { display: none; }
.dialog { width: 100%; max-width: 28rem; padding: 1rem; border-radius: 0.75rem; background: var(--panel); }
.dialog-head { display: flex; align-items: center; justify-content: space-between; }
.dialog-head h2 { margin: 0; font-size: 1.125rem; }
.dialog input { width: 100%; margin: 0.5rem 0; padding: 0.75rem; font: inherit; color: var(--fg);
                background: var(--bg); border: 1px solid var(--line); border-radius: 0.5rem; }
.row { display: flex; gap: 0.5rem; }
.row button { flex: 1; }
.hint { min-height: 1.25rem; color: var(--muted); font-size: 0.875rem; }
```

**`settings.js`** (task 4.1), exactly:

```js
// settings.js — the settings dialog: help for leaving the captive-portal window.

export const ROVER_URL = 'http://192.168.4.1/';
export const COPY_OK = 'Address copied.';
export const COPY_FAIL = 'Select the address and copy it.';
export const OPEN_FAIL = 'Your phone blocked this. Copy the address instead.';

/** Help text naming the rover's network, or a generic name when unknown. */
export function settingsMessage(ssid) {
  const network = ssid ? ssid : "the rover's Wi-Fi";
  return `Having trouble? Open ${ROVER_URL} in Safari or Chrome while connected to ${network}.`;
}

/** The `ssid` field of GET /status, or '' on any failure. */
export async function loadSsid(fetchFn) {
  try {
    const r = await fetchFn('/status', { cache: 'no-store' });
    const s = await r.json();
    return typeof s.ssid === 'string' ? s.ssid : '';
  } catch {
    return '';
  }
}

/** Select the address field and copy it; true when the copy succeeded. */
export function copyAddress(input, doc) {
  input.focus();
  input.select();
  try {
    return doc.execCommand('copy') === true;
  } catch {
    return false;
  }
}

/** Ask the phone to open the rover's address in a browser tab; false when blocked. */
export function openInBrowser(win) {
  try {
    return win.open(ROVER_URL, '_blank') != null;
  } catch {
    return false;
  }
}

/** Show/hide logic for a modal whose backdrop element is `root`. */
export function createModal(root, onOpen) {
  return {
    open() {
      root.hidden = false;
      if (onOpen) onOpen();
    },
    close() {
      root.hidden = true;
    },
    isOpen() {
      return !root.hidden;
    },
    onKey(e) {
      if (e.key === 'Escape') root.hidden = true;
    },
    onBackdrop(e) {
      if (e.target === root) root.hidden = true;
    },
  };
}
```

**`main.js`** (task 4.2), exactly. It is the only module that touches the
DOM directly; it has no unit tests:

```js
// main.js — connects the page modules to the DOM. Covered by HIL checks only.
import {
  ROVER_URL, COPY_OK, COPY_FAIL, OPEN_FAIL,
  settingsMessage, loadSsid, copyAddress, openInBrowser, createModal,
} from './settings.js';

const $ = (id) => document.getElementById(id);

const settings = createModal($('settings'), async () => {
  $('settings-address').value = ROVER_URL;
  $('settings-result').textContent = '';
  $('settings-message').textContent = settingsMessage('');
  $('settings-message').textContent = settingsMessage(await loadSsid((u, o) => fetch(u, o)));
});

$('settings-open').addEventListener('click', () => settings.open());
$('settings-close').addEventListener('click', () => settings.close());
$('settings').addEventListener('click', (e) => settings.onBackdrop(e));
document.addEventListener('keydown', (e) => settings.onKey(e));
$('settings-address').addEventListener('focus', (e) => e.target.select());
$('settings-copy').addEventListener('click', () => {
  $('settings-result').textContent = copyAddress($('settings-address'), document) ? COPY_OK : COPY_FAIL;
});
$('settings-browser').addEventListener('click', () => {
  $('settings-result').textContent = openInBrowser(window) ? '' : OPEN_FAIL;
});
```

`ROVER_URL` repeats `CONFIG_WIFI_AP_IP_STR`. A page can't read `config.h`;
if the AP address ever changes, both must change.

### D9. Docs — `AGENTS.md`, `docs/reference/layout-xiao.md`, `tools/README.md`

- `AGENTS.md` "Conventions": add, after the "Tests" bullet:
  "- Web UI (`firmware/xiao/web/`): plain ES modules and CSS, no npm packages,
  no build step, no external URLs. Each script except `main.js` has
  `firmware/xiao/test-web/<name>.test.mjs` (`node:test`, at least 90 % line
  coverage). Each served file is one line in
  `firmware/xiao/include/web_assets.def` and one `EMBED_TXTFILES` entry."
- `docs/reference/layout-xiao.md`:
  - In the Skeleton, the `web/` line becomes
    `├── web/                   # Page files, embedded in the firmware (see web_assets.def)`,
    followed by `├── test-web/              # node:test tests for web/ scripts; never embedded`.
  - Under `include/`, add `│   ├── web_assets.def     # One WEB_ASSET line per served page file`.
  - Replace the "Embedded files" bullet with: "**Embedded files:** each file in
    `web/` has one `WEB_ASSET(path, symbol, type)` line in
    `include/web_assets.def` and one `EMBED_TXTFILES` line in
    `src/CMakeLists.txt`. `web_server_idf.cpp` serves them at `/` and
    `/assets/<name>`. The `web-assets` rule checks that the three agree."
- `tools/README.md`:
  - The `run-checks.sh` table row reads "run secrets, docs, specs, format,
    rules, lint, build and test (Unity, and `test:web` for page scripts); the
    only definition of "done"".
  - Under "## `run-checks.sh`", after the paragraph that starts "A failing
    step", add: "`test:web` runs with the xiao board. It runs `node --check`
    on `firmware/xiao/web/*.js`, then `node:test` on
    `firmware/xiao/test-web/*.test.mjs`, and fails any script other than
    `main.js` that is below 90 % line coverage."

### D10. Tests

Unity (env `test_xiao_esp32s3`); every test is registered with `RUN_TEST` in
`test/test_main.cpp`. A test that compares a whole status JSON from
`web_server` calls `wifi_mgr_init()` and then
`obsidian::hal::mock::log_clear()` first, so the SSID doesn't depend on test
order.

| Task | File | Tests |
| --- | --- | --- |
| 2.1 | `test/test_wifi_mgr.cpp` | `test_wifi_mgr_ssid_after_init`, `test_wifi_mgr_ssid_empty_after_mac_fail`, `test_wifi_mgr_ssid_empty_after_start_fail` |
| 2.2 | `test/test_web_status.cpp` | `test_web_status_ssid`, `test_web_status_longest_fits` (and the four updated strings below) |
| 2.3 | `test/test_web_server.cpp` | `test_web_server_status_has_ssid` (and two updated tests below) |
| 3.1 | `test/test_web_assets.cpp` | `test_web_assets_find_index`, `test_web_assets_find_ignores_query`, `test_web_assets_unknown`, `test_web_assets_get_out_of_range` |

Notes:
- `test_wifi_mgr_ssid_after_init`: `wifi_mgr_init()` → `wifi_mgr_ssid()` is `"obsidian-A1B2"`.
- `test_wifi_mgr_ssid_empty_after_mac_fail`: `wifi_mgr_init()` succeeds,
  then `set_read_mac_ok(false)` and `wifi_mgr_init()` → `""`.
- `test_wifi_mgr_ssid_empty_after_start_fail`: as above with `set_start_ap_ok(false)` → `""`.
- Updated in `test_web_status.cpp`: `link_up`, `link_down_silent`,
  `link_down_since_boot` and `version_mismatch` expect their old strings with
  `,"ssid":""` inserted before the final `}`. Their `web_status_t` must be
  value-initialized (`web_status_t s = {};`) so `ssid` is `nullptr`.
- `test_web_status_ssid`: the `link_up` struct with `ssid = "obsidian-A1B2"` →
  `{"v":1,"link":true,"mv":7412,"ma":350,"flags":0,"ctl":false,"err":"","err_detail":"","ssid":"obsidian-A1B2"}`.
- `test_web_status_longest_fits`: link false, battery 65535 / −32768 / 255,
  `ctl` true, `NO_REPLY` with `ever_rx` and `silent_ms` 4294967295, ssid
  `"obsidian-A1B2"`, into a `CONFIG_WEB_STATUS_BUF_SIZE` buffer → returns
  more than 0 and less than `CONFIG_WEB_STATUS_BUF_SIZE`.
- Updated in `test_web_server.cpp`: `status_before_link` and
  `snapshot_every_100ms` call `wifi_mgr_init()` and `log_clear()` first.
  They expect their old strings with `,"ssid":"obsidian-A1B2"` inserted
  before the final `}`.
- `test_web_server_status_has_ssid`: `wifi_mgr_init()`, `link_mgr_init()`,
  `web_server_init()` → `web_server_status_json(false, …)` contains
  `"ssid":"obsidian-A1B2"`.
- `test_web_assets_find_index`: `web_assets_find("/") == 0` and
  `web_assets_get(0)->content_type` is `"text/html; charset=utf-8"`.
- `test_web_assets_find_ignores_query`: `"/?x=1"` and `"/#top"` → 0.
- `test_web_assets_unknown`: `"/assets/nope.js"`, `""`, `"/x"`, `"//"` and `nullptr` → -1.
- `test_web_assets_get_out_of_range`: `get(-1)` and
  `get(static_cast<int>(web_assets_count()))` → `nullptr`.

node:test (`firmware/xiao/test-web/settings.test.mjs`, task 4.1). It imports
from `'node:test'`, `'node:assert/strict'` and `'../web/settings.js'`. Test
names, each a `test('<name>', …)`:
- `settingsMessage names the SSID`: `settingsMessage('obsidian-A1B2')` is
  `"Having trouble? Open http://192.168.4.1/ in Safari or Chrome while connected to obsidian-A1B2."`.
- `settingsMessage without an SSID`: `settingsMessage('')` ends with
  `"connected to the rover's Wi-Fi."`.
- `loadSsid returns the ssid field`: the fake fetch records its arguments and
  resolves to `{ json: async () => ({ v: 1, ssid: 'obsidian-A1B2' }) }` →
  `'obsidian-A1B2'`, called with `'/status'` and `{ cache: 'no-store' }`.
- `loadSsid returns empty without the field`: JSON `{ v: 1 }` → `''`.
- `loadSsid returns empty when fetch fails`: the fake rejects → `''`.
- `copyAddress selects and copies`: the fake input counts `focus()` and
  `select()` calls; the fake doc's `execCommand(c)` records `c` and returns
  true → true, `'copy'`, one of each call.
- `copyAddress reports failure`: `execCommand` returns false → false; it throws → false.
- `openInBrowser opens the rover URL in a new tab`: the fake `win.open`
  records its arguments and returns `{}` → true, `(ROVER_URL, '_blank')`.
- `openInBrowser reports a blocked window`: returns `null` → false; throws → false.
- `createModal opens and closes`: `root = { hidden: true }`, `onOpen` counts
  calls; `open()` → `hidden` false, one call, `isOpen()` true; `close()` →
  `hidden` true, `isOpen()` false. `createModal(root)` with no `onOpen` opens
  without throwing.
- `createModal closes on Escape`: open; `onKey({ key: 'a' })` → still open;
  `onKey({ key: 'Escape' })` → closed.
- `createModal closes on a backdrop tap only`: open;
  `onBackdrop({ target: {} })` → still open; `onBackdrop({ target: root })` → closed.

## Risks / Trade-offs

- [`window.open` from iOS's captive-portal window may do nothing] → the
  dialog says so, and offers Copy and the address to type.
- [`document.execCommand('copy')` is deprecated] → it is the only copy that
  works on a plain `http://` page. When it fails, the text is already selected
  for a manual copy.
- [The coverage table format belongs to Node] → if a Node update changes it,
  the awk finds no rows and passes silently. The `web-test` rule still
  requires a test file per script. Pinning Node is the dev container's job.
- [Wildcard matching applies to every URI] → the handlers without `*` (`/`,
  `/status`, `/ws`) still match exactly.

## Open Questions

None.
