# Tasks

## 1. Shared protocol header

- [x] 1.1 Create `firmware/shared/protocol.h` per design D1; verify `tools/run-checks.sh all --only rules,format` passes.

## 2. Protocol tests

- [ ] 2.1 Add `firmware/xiao/test/test_protocol.cpp` and `firmware/xiao/test/test_protocol_c.c` with the tests from design D2, registered in `firmware/xiao/test/test_main.cpp`; verify `tools/run-checks.sh xiao` passes with the 15 `test_protocol_*` tests.
- [ ] 2.2 Copy both files byte-for-byte to `firmware/atmega/test/` and register the same tests in `firmware/atmega/test/test_main.cpp`; verify `tools/run-checks.sh atmega --all-files` prints `VERIFY PASS` with the 15 `test_protocol_*` tests.

## HIL checks (user)

None in this change (host-only). The link wiring is checked with the handshake in `add-xiao-link-manager`.
