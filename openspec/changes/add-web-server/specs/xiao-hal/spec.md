# Spec Delta

## ADDED Requirements

### Requirement: Critical sections

The HAL SHALL provide `hal::critical_enter()` and `hal::critical_exit()`, one
shared critical section usable from any task, so the main loop and ESP-IDF
tasks (such as the HTTP server's) can share small structs. Code SHALL hold it
only to copy plain data: never to log, wait, or call another module or
ESP-IDF. The mock SHALL count the current depth and the number of entries.

#### Scenario: Mock tracks depth

- **WHEN** a host test calls `critical_enter()` and then `critical_exit()`
- **THEN** the mock's depth is 1 between the calls and 0 after, and its entry count went up by one

#### Scenario: HIL: Shared between tasks

- **WHEN** a browser polls `/status` several times a second for a minute
- **THEN** the XIAO neither panics nor resets and the link stays up
