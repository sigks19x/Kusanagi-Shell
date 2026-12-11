#!/usr/bin/env bash
# Install the generated colour theme as a tiny extension ("Kusanagi") in every VS Code-family editor found:
# VS Code, VSCodium, Code OSS, Insiders, Cursor, Windsurf, and their Flatpaks. Pick it once with
# Preferences → Color Theme → Kusanagi; after that it follows every palette change.
set -euo pipefail

source_json="${XDG_CACHE_HOME:-$HOME/.cache}/kusanagi/vscode-theme.json"
[ -f "$source_json" ] || { echo "Error: $source_json not found" >&2; exit 1; }
ext_id="kusanagi.kusanagi-theme"
ext_dir_name="$ext_id-1.0.0"

roots=(
    "$HOME/.vscode/extensions" "$HOME/.vscode-oss/extensions" "$HOME/.vscode-insiders/extensions"
    "$HOME/.cursor/extensions" "$HOME/.windsurf/extensions"
    "$HOME/.var/app/com.visualstudio.code/data/vscode/extensions"
    "$HOME/.var/app/com.vscodium.codium/data/codium/extensions"
)

found=0
for root in "${roots[@]}"; do
    [ -d "$root" ] || continue
    found=1
    dir="$root/$ext_dir_name"
    mkdir -p "$dir/themes"
    cmp -s "$source_json" "$dir/themes/kusanagi-color-theme.json" || cp -f "$source_json" "$dir/themes/kusanagi-color-theme.json"
    [ -f "$dir/package.json" ] || cat >"$dir/package.json" <<'JSON'
{
  "name": "kusanagi-theme",
  "displayName": "Kusanagi",
  "description": "Your Kusanagi desktop's colours, kept in sync by Kusanagi.",
  "publisher": "kusanagi",
  "version": "1.0.0",
  "engines": { "vscode": "^1.60.0" },
  "categories": ["Themes"],
  "contributes": {
    "themes": [{ "label": "Kusanagi", "uiTheme": "vs-dark", "path": "./themes/kusanagi-color-theme.json" }]
  }
}
JSON
    # Newer editors list installed extensions in extensions.json; add ours once so it isn't treated as stray.
    if [ -f "$root/extensions.json" ] && command -v python3 >/dev/null 2>&1; then
        python3 -I - "$root/extensions.json" "$dir" "$ext_id" "$ext_dir_name" <<'PY' || true
import json, sys
path, location, ext_id, rel = sys.argv[1:5]
try:
    data = json.load(open(path))
except Exception:
    sys.exit(0)
if not isinstance(data, list) or any(isinstance(e, dict) and e.get("identifier", {}).get("id") == ext_id for e in data):
    sys.exit(0)
data.append({"identifier": {"id": ext_id}, "version": "1.0.0",
             "location": {"$mid": 1, "path": location, "scheme": "file"}, "relativeLocation": rel})
json.dump(data, open(path, "w"))
PY
    fi
done

[ "$found" = 1 ] || echo "Warning: no VS Code-family editor found" >&2
exit 0
