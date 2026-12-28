# Spec Delta

## Purpose

The browser page the operator opens on the rover's access point: plain
JavaScript modules served by the XIAO, working with no internet. Every
script except `main.js` is unit-tested on the host with `node:test`;
anything that needs a real browser is a HIL check.

## ADDED Requirements

### Requirement: Page shell

`/` SHALL load a dark, mobile-first page with a header showing "Obsidian"
and a settings cog in the upper right corner. The page SHALL load nothing
from outside the rover.

#### Scenario: HIL: Page loads

- **WHEN** a phone joined to the AP opens `http://192.168.4.1/`, in its browser and in its captive-portal window, on Android (Chrome) and iOS 16 or later (Safari)
- **THEN** the page shows the header and the cog, with no failed requests in the browser's developer tools

### Requirement: Settings dialog

Tapping the cog SHALL open a settings dialog showing the help text
`Having trouble? Open http://192.168.4.1/ in Safari or Chrome while connected to <ssid>.`
(with `the rover's Wi-Fi` when the SSID is unknown), a read-only field with
`http://192.168.4.1/`, a Copy button and an Open in browser button. The
dialog SHALL close with its close button, a tap on the backdrop, or Escape.

#### Scenario: Help names the network

- **WHEN** the help text is built for SSID `obsidian-A1B2`
- **THEN** it is `Having trouble? Open http://192.168.4.1/ in Safari or Chrome while connected to obsidian-A1B2.`

#### Scenario: SSID from the status

- **WHEN** the dialog reads the SSID with a fetch that returns `{"v":1,"ssid":"obsidian-A1B2"}`, then one that fails
- **THEN** it gets `obsidian-A1B2`, then an empty string

#### Scenario: Closing

- **GIVEN** the dialog is open
- **WHEN** a key other than Escape is pressed, or something inside the dialog is tapped
- **THEN** it stays open, and it closes on Escape or a tap on the backdrop

#### Scenario: HIL: Settings on phones

- **WHEN** the cog is tapped on Android and on an iPhone, from the browser and from the captive-portal window
- **THEN** the dialog shows the rover's SSID, and closes with ×, a backdrop tap and (on a laptop) Escape

### Requirement: Leaving the captive-portal window

Copy SHALL select the address and copy it, showing `Address copied.`, or
`Select the address and copy it.` when copying fails. Open in browser SHALL
ask the phone to open `http://192.168.4.1/` in a new browser tab, showing
`Your phone blocked this. Copy the address instead.` when it is blocked.

#### Scenario: Copy

- **WHEN** Copy runs and the document's copy command succeeds, then fails, then throws
- **THEN** the address field was focused and selected, and the results are success, failure and failure

#### Scenario: Open in browser

- **WHEN** Open in browser runs and the window opens, then is blocked
- **THEN** `http://192.168.4.1/` was opened with target `_blank`, and the results are success and failure

#### Scenario: HIL: Regular browser

- **WHEN** Copy and Open in browser are tapped in the captive-portal window on Android and on an iPhone
- **THEN** the address can be pasted into the regular browser and the page loads there; Open in browser opens it directly where the phone allows it, and otherwise shows the blocked message
