# Spec Delta

## ADDED Requirements

### Requirement: Module boot sequence

`app_init()` SHALL log `XIAO firmware starting`, initialize each module in the
order given in the XIAO change that added it (`wifi_mgr` first, then
`link_mgr`, then later modules), log one `<module>: OK` or `<module>: FAIL`
line after each module's own init lines, log the summary line from
`app_format_summary`, and return true only when every module initialized.
`app_main` SHALL call `app_init()` once, SHALL enter the main loop whatever it
returned, and SHALL NOT return.

#### Scenario: Boot log order

- **WHEN** a host test calls `app_init()` with the mocks' defaults
- **THEN** it returns true, the captured log starts with `XIAO firmware starting`, has one `<module>: OK` line per module in init order, and ends with `XIAO firmware initialized — all subsystems ready`

#### Scenario: HIL: Modules initialize

- **WHEN** the firmware boots
- **THEN** every module reports `OK` and no panic or reset follows

## REMOVED Requirements

### Requirement: Boot sequence

**Reason**: It named the `uart_if` stub, which `add-xiao-link-manager` replaced
with `link_mgr`, and listed an exact log that grows with every module.
**Migration**: Replaced by "Module boot sequence", which states the order rule
once; each module's change gives its exact boot lines.

### Requirement: Module stubs

**Reason**: No stub module remains: `add-xiao-link-manager` replaced the
`uart_if` stub and this change replaces the `wifi_mgr` stub.
**Migration**: `wifi_mgr` behavior is specified in `xiao-wifi-ap`; the link
transport in `xiao-link-manager`.
