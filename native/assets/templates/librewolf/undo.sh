#!/usr/bin/env bash
# Remove Kusanagi's colours from every LibreWolf profile. The stylesheets pref
# stays in user.js, since other userChrome.css rules may depend on it.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

while IFS= read -r profile; do
    [ -n "$profile" ] || continue
    for sheet in "$profile/chrome/userChrome.css" "$profile/chrome/userContent.css"; do
        [ -f "$sheet" ] || continue
        tmp="$(mktemp "${sheet}.tmp.XXXXXX")"
        grep -vF '@import url("kusanagi.css");' "$sheet" >"$tmp" || true
        if [ -s "$tmp" ]; then
            cmp -s "$sheet" "$tmp" || cat "$tmp" >"$sheet"
        else
            rm -f -- "$sheet"
        fi
        rm -f "$tmp"
    done
    rm -f -- "$profile/chrome/kusanagi.css"
done < <(bash "$here/profiles.sh")

rm -f -- "${XDG_CACHE_HOME:-$HOME/.cache}/kusanagi/librewolf.css"
