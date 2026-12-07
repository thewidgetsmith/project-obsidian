#!/usr/bin/env bash
#
# tools/start-opencode.sh — check the LiteLLM secret files, then start OpenCode.
#
# Usage: tools/start-opencode.sh [opencode arguments...]
#
# opencode.json reads the LiteLLM endpoint and key from files outside the repo
# ({file:~/.config/litellm/obsidian.base-url} and obsidian.api-key), so
# OpenCode finds them however it is started: from this script, from Orca or
# as a plain `opencode`. This script only checks the files exist and are
# private before starting OpenCode. Setup: tools/obsidian.env.example.
#
# The optional cloud reviewers are switched by OBSIDIAN_CLOUD_REVIEWERS in
# ~/.config/litellm/obsidian.env (or OBSIDIAN_ENV_FILE), read by the plugin
# .opencode/plugins/cloud-reviewers.js.

set -euo pipefail
dir="$HOME/.config/litellm"
for name in obsidian.base-url obsidian.api-key; do
    file="$dir/$name"
    if [ ! -s "$file" ]; then
        echo "start-opencode.sh: $file is missing or empty. See tools/obsidian.env.example" >&2
        exit 2
    fi
    if [ -n "$(find "$file" -perm /077)" ]; then
        echo "start-opencode.sh: warning: $file is readable by others; run: chmod 600 $file" >&2
    fi
done
exec opencode "$@"
