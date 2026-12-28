# Proposal

## Why

The captive portal sends a phone to the rover's page when it joins, but a
user who closes the sign-in sheet and opens a browser later needs an
address to type. `http://obsidian.local/` is easier to remember than
`http://192.168.4.1/`. Phones resolve `.local` names only through multicast
DNS, which the captive DNS server does not answer. Part 5 of 5 of the XIAO
Wi-Fi web server (roadmap 004).

## What Changes

- Add the managed component `espressif/mdns` (a new third-party dependency,
  approved by the user while planning roadmap 004) through
  `firmware/xiao/src/idf_component.yml`, and commit the
  `firmware/xiao/dependencies.lock` the build writes, so every build uses the
  same version.
- Add `mdns_svc`: at boot it advertises the host name `obsidian` and an
  `_http._tcp` service on port 80 named "Obsidian rover", through a thin
  adapter.
- Initialize `mdns_svc` at boot after `captive_dns`.
- Ignore `managed_components/` in git and document the dependency in the
  toolchain page.

## Capabilities

### New Capabilities

- `xiao-mdns`: the rover's `.local` name and HTTP service announcement.

### Modified Capabilities

None.

## Impact

- New: `firmware/xiao/include/mdns_svc.h`, `firmware/xiao/src/mdns_svc.cpp`,
  `firmware/xiao/include/mdns_svc_idf.h`, `firmware/xiao/src/mdns_svc_idf.cpp`,
  `firmware/xiao/src/idf_component.yml`, `firmware/xiao/dependencies.lock`,
  `firmware/xiao/test/test_mdns_svc.cpp`.
- Changed: `firmware/xiao/include/config.h`, `firmware/xiao/src/app.cpp`,
  `firmware/xiao/test/test_app.cpp`, `firmware/xiao/test/test_mock_net.h`,
  `firmware/xiao/test/test_mock_net.cpp`, `firmware/xiao/test/test_net_mock.cpp`, `firmware/xiao/test/test_main.cpp`,
  `firmware/xiao/platformio.ini`, `.gitignore`, `docs/reference/toolchain.md`.
- New third-party dependency: `espressif/mdns` (Espressif's own component,
  Apache-2.0), approved by the user. The first board build downloads it from
  the ESP Component Registry, so the dev container needs network access once.
- Out of scope, and the change that picks it up:
  - The web UI itself: roadmap 005.
  - Station mode, where mDNS would also announce the rover on a home
    network: not planned.
- HIL (user): on a phone or laptop joined to the AP, `http://obsidian.local/`
  opens the placeholder page; `dns-sd -B _http._tcp` (macOS) or
  `avahi-browse -rt _http._tcp` (Linux) lists "Obsidian rover" on port 80.
