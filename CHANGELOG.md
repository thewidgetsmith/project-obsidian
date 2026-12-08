# Changelog

All notable changes to Project Obsidian are documented here.

## [Unreleased]

### Added
- XIAO ESP32-S3 firmware foundation (`firmware/xiao/`): build skeleton
  (PlatformIO + ESP-IDF, native host test env), `config.h`, the
  `obsidian::hal` HAL interface with its ESP-IDF implementation, a host test
  mock, `obsidian::utils` helpers (logging, bit ops, clamp, hex/decimal
  formatting), `wifi_mgr` and `uart_if` stubs, and the app boot sequence
  (`app_init` / `app_loop_once`) wired into `main.cpp`.
- 28 Unity host unit tests covering the HAL mock, utils, module stubs and the
  app boot sequence.

This change unblocks the follow-up changes `add-wifi-server` and
`add-xiao-link-manager`.