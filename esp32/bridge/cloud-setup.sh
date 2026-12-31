#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Setup script for a cloud coding session. It places the thin client and writes the memory rule where the agent reads it.
# It never touches the address or the key: those are the environment variables DUGERIOR_BOARD and DUGERIOR_KEY_HEX,
# read later, when the agent calls the client. Setup scripts may run before those variables exist and may be cached.
# usage: cloud-setup.sh [folder that holds dugerior_board.py]
set -eu
umask 077
from=${1:-$(cd "$(dirname "$0")" && pwd)}
to=$HOME/.dugerior-board
mkdir -p "$to"; chmod 700 "$to"
cp "$from/dugerior_board.py" "$to/dugerior_board.py"
rule() { printf '%s\n' '<!-- dugerior: begin -->'; python3 "$to/dugerior_board.py" rule; printf '%s\n' '<!-- dugerior: end -->'; }
for file in "$HOME/.claude/CLAUDE.md" "$HOME/.codex/AGENTS.md" "$HOME/.gemini/GEMINI.md"; do
    mkdir -p "$(dirname "$file")"; touch "$file"
    kept=$(sed '/^<!-- dugerior: begin -->$/,/^<!-- dugerior: end -->$/d' "$file")
    { [ -z "$kept" ] || printf '%s\n\n' "$kept"; rule; } > "$file.new"
    mv "$file.new" "$file"
done
echo "Dugerior: client and memory rule are in place."
