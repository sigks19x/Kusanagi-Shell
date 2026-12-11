#!/usr/bin/env bash
# Print each Firefox profile directory, one per line.
set -euo pipefail
: "${HOME?}"
config_dir="${XDG_CONFIG_HOME:-$HOME/.config}"
for root in \
    "$HOME/.mozilla/firefox" \
    "$config_dir/mozilla/firefox" \
    "$HOME/.var/app/org.mozilla.firefox/.mozilla/firefox" \
    "$HOME/.var/app/org.mozilla.firefox/config/mozilla/firefox" \
    "$HOME/snap/firefox/common/.mozilla/firefox"; do
    [ -d "$root" ] || continue
    for profile in "$root"/*/; do
        [ -f "${profile}prefs.js" ] && printf '%s\n' "${profile%/}"
    done
done
exit 0
