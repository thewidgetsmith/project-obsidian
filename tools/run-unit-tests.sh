#!/usr/bin/env bash
# tools/run-unit-tests.sh — run only the test step of tools/run-checks.sh. Takes the same
# arguments (boards, --fix, --all-files); see tools/run-checks.sh --help.
exec "$(dirname "${BASH_SOURCE[0]}")/run-checks.sh" --only test "$@"
