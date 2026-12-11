#!/usr/bin/env bash
# Reload the colour scheme in every running Neovim that uses it (servers in $XDG_RUNTIME_DIR and /tmp).
set -euo pipefail
command -v nvim >/dev/null 2>&1 || exit 0
shopt -s nullglob
for sock in "${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"/nvim.*.0 /tmp/nvim.*/0 /tmp/nvim*/*/nvim.*.0; do
    [ -S "$sock" ] || continue
    name="$(timeout 2 nvim --server "$sock" --remote-expr 'get(g:, "colors_name", "")' 2>/dev/null || true)"
    [ "$name" = kusanagi ] && timeout 2 nvim --server "$sock" --remote-send '<Cmd>colorscheme kusanagi<CR>' >/dev/null 2>&1 || true
done
exit 0
