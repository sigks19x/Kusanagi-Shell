#!/usr/bin/env bash
# Copy the generated colours into every LibreWolf profile and import them from
# userChrome.css and userContent.css. LibreWolf reads these at startup.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source_css="${XDG_CACHE_HOME:-$HOME/.cache}/kusanagi/librewolf.css"
import_line='@import url("kusanagi.css");'
pref_line='user_pref("toolkit.legacyUserProfileCustomizations.stylesheets", true);'

if [ ! -f "$source_css" ]; then
    echo "Error: $source_css not found" >&2
    exit 1
fi

# @import only works before every other rule, so put it on the first line.
ensure_import() {
    local sheet="$1"
    if [ ! -f "$sheet" ]; then
        printf '%s\n' "$import_line" >"$sheet"
        return
    fi
    grep -qF "$import_line" "$sheet" && return
    local tmp
    tmp="$(mktemp "${sheet}.tmp.XXXXXX")"
    { printf '%s\n' "$import_line"; cat "$sheet"; } >"$tmp"
    cat "$tmp" >"$sheet"
    rm -f "$tmp"
}

# Kusanagi's corner radius and font (settings.json "look"), so LibreWolf matches the shell.
look_css() {
    local settings="${XDG_CONFIG_HOME:-$HOME/.config}/kusanagi/settings.json"
    command -v python3 >/dev/null 2>&1 && [ -f "$settings" ] || return 0
    python3 -I - "$settings" <<'PY' 2>/dev/null || true
import json, sys
look = json.load(open(sys.argv[1])).get("look", {})
rules = []
radius = look.get("radius")
if isinstance(radius, (int, float)) and 0 <= radius <= 40:
    rules.append(f"--kusanagi-radius: {radius:g}px;")
font = look.get("font")
if isinstance(font, str) and font and all(c not in font for c in '";{}\\<>'):
    rules.append(f'--kusanagi-font: "{font}";')
if rules:
    print('@-moz-document url-prefix("chrome:") { :root { ' + " ".join(rules) + " } }")
PY
}

profile_css="$(mktemp)"
trap 'rm -f "$profile_css"' EXIT
{ cat "$source_css"; look_css; } >"$profile_css"

found=0
while IFS= read -r profile; do
    [ -n "$profile" ] || continue
    found=1
    mkdir -p "$profile/chrome"
    if ! cmp -s "$profile_css" "$profile/chrome/kusanagi.css"; then
        cp -f "$profile_css" "$profile/chrome/kusanagi.css"
    fi
    ensure_import "$profile/chrome/userChrome.css"
    ensure_import "$profile/chrome/userContent.css"
    # LibreWolf ignores userChrome.css unless this pref is on. Append, never rewrite user.js.
    if ! grep -qs 'toolkit.legacyUserProfileCustomizations.stylesheets", *true' "$profile/user.js"; then
        printf '%s\n' "$pref_line" >>"$profile/user.js"
    fi
done < <(bash "$here/profiles.sh")

[ "$found" = 1 ] || echo "Warning: no LibreWolf profile found" >&2
