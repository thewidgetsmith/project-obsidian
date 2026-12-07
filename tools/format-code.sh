#!/usr/bin/env bash
# tools/format-code.sh — run only the format step of tools/run-checks.sh. Takes the same
# arguments (boards, --fix, --all-files); see tools/run-checks.sh --help.
exec "$(dirname "${BASH_SOURCE[0]}")/run-checks.sh" --only format "$@"
