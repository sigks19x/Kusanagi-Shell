#!/usr/bin/env bash
set -euo pipefail

# Adds `source=~/.config/s9wm/kusanagi-colors.conf` to the s9wm config once, then reloads it.
config_dir="${XDG_CONFIG_HOME:-$HOME/.config}"
config_file="$config_dir/s9wm/config.conf"

# s9wm expands ~ in source paths; keep it tilde'd so the path stays portable.
if [[ "$config_dir" == "$HOME"/* ]]; then
    include_dir="~/${config_dir#"$HOME"/}"
else
    include_dir="$config_dir"
fi
include_line="source=$include_dir/s9wm/kusanagi-colors.conf"

if [ ! -f "$config_file" ]; then
    printf 'Warning: %s is missing; add this line to your s9wm config:\n%s\n' "$config_file" "$include_line" >&2
    exit 1
fi

if ! grep -Eq '^[[:space:]]*source(_optional|-optional)?[[:space:]]*=[[:space:]]*.*kusanagi-colors\.conf' "$config_file"; then
    printf '\n%s\n' "$include_line" >>"$config_file"
fi

s9msg dispatch reload_config 2>/dev/null || true
