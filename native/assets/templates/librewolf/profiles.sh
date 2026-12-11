#!/usr/bin/env bash
# Print each LibreWolf profile directory, one per line.
set -euo pipefail
: "${HOME?}"
config_dir="${XDG_CONFIG_HOME:-$HOME/.config}"
for root in \
    "$HOME/.librewolf" \
    "$config_dir/librewolf/librewolf" \
    "$HOME/.var/app/io.gitlab.librewolf-community/.librewolf" \
    "$HOME/.var/app/io.gitlab.librewolf-community/config/librewolf/librewolf"; do
    [ -d "$root" ] || continue
    for profile in "$root"/*/; do
        [ -f "${profile}prefs.js" ] && printf '%s\n' "${profile%/}"
    done
done
exit 0
