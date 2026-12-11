#!/usr/bin/env bash
# Remove the Kusanagi theme extension from every VS Code-family editor.
set -euo pipefail
for root in "$HOME/.vscode/extensions" "$HOME/.vscode-oss/extensions" "$HOME/.vscode-insiders/extensions" \
            "$HOME/.cursor/extensions" "$HOME/.windsurf/extensions" \
            "$HOME/.var/app/com.visualstudio.code/data/vscode/extensions" \
            "$HOME/.var/app/com.vscodium.codium/data/codium/extensions"; do
    rm -rf -- "$root/kusanagi.kusanagi-theme-1.0.0"
    if [ -f "$root/extensions.json" ] && command -v python3 >/dev/null 2>&1; then
        python3 -I - "$root/extensions.json" <<'PY' || true
import json, sys
path = sys.argv[1]
data = json.load(open(path))
if isinstance(data, list):
    json.dump([e for e in data if not (isinstance(e, dict) and e.get("identifier", {}).get("id") == "kusanagi.kusanagi-theme")], open(path, "w"))
PY
    fi
done
rm -f -- "${XDG_CACHE_HOME:-$HOME/.cache}/kusanagi/vscode-theme.json"
