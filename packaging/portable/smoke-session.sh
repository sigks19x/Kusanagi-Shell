#!/bin/bash
# Run under dbus-run-session as a regular user in a disposable test container.
set -euo pipefail
bundle=$(realpath "$1")
work=$(mktemp -d)
export XDG_RUNTIME_DIR="$work/runtime" XDG_CONFIG_HOME="$work/config" XDG_CACHE_HOME="$work/cache"
export XDG_STATE_HOME="$work/state" XDG_SESSION_TYPE=wayland
mkdir -p "$XDG_RUNTIME_DIR" "$XDG_CONFIG_HOME/kusanagi"
chmod 700 "$XDG_RUNTIME_DIR"
# A scripted widget on the bar, so every smoke run also loads and runs a Luau module.
mkdir -p "$XDG_CONFIG_HOME/kusanagi/modules"
cp "$bundle/usr/share/kusanagi/assets/scripts/examples/clock.luau" "$XDG_CONFIG_HOME/kusanagi/modules/clock.luau"
printf '{"polkit":{"enabled":false},"idle":{"enabled":false},"bars":[{"position":"top","size":30,"start":[{"type":"workspaces"}],"end":[{"type":"script","name":"clock"}]}]}\n' \
  > "$XDG_CONFIG_HOME/kusanagi/settings.json"
printf 'output * mode 1280x720\nxwayland disable\n' > "$work/sway.conf"
compositor= shell_pid=
cleanup() {
  [ -z "$shell_pid" ] || kill "$shell_pid" 2>/dev/null || true
  [ -z "$compositor" ] || kill "$compositor" 2>/dev/null || true
  cat "$work/sway.log" "$work/shell.log" 2>/dev/null || true
  find "$work/cache" -type f -name '*.log' -exec tail -80 {} \; 2>/dev/null || true
  rm -rf "$work"
}
trap cleanup EXIT
WLR_BACKENDS=headless WLR_HEADLESS_OUTPUTS=1 WLR_LIBINPUT_NO_DEVICES=1 \
  WLR_RENDERER=pixman sway -c "$work/sway.conf" > "$work/sway.log" 2>&1 &
compositor=$!
for attempt in {1..50}; do
  socket=$(find "$XDG_RUNTIME_DIR" -maxdepth 1 -type s -name 'wayland-*' -print -quit)
  [ -z "$socket" ] || break
  kill -0 "$compositor"
  sleep 0.2
done
test -n "$socket"
export WAYLAND_DISPLAY="${socket##*/}"
export LIBGL_ALWAYS_SOFTWARE=1
t0=$(date +%s%N)
"$bundle/usr/bin/kusanagi-shell" > "$work/shell.log" 2>&1 &
shell_pid=$!
for attempt in {1..75}; do
  if "$bundle/usr/bin/kusanagi-shell" msg status; then
    startup_ms=$(( ($(date +%s%N) - t0) / 1000000 ))
    sleep 2
    "$bundle/usr/bin/kusanagi-shell" msg status
    # Performance budget (software rendering in a container, so generous): up within 15 s, under 3% of a
    # core while idle, under 400 MB resident.
    pid=$(pgrep -n -x kusanagi-shell || echo "$shell_pid")
    tck=$(getconf CLK_TCK)
    a=$(awk '{print $14+$15}' "/proc/$pid/stat"); sleep 10; b=$(awk '{print $14+$15}' "/proc/$pid/stat")
    idle_permille=$(( (b - a) * 1000 / tck / 10 ))
    rss_mb=$(( $(awk '/VmRSS/ {print $2}' "/proc/$pid/status") / 1024 ))
    echo "startup ${startup_ms} ms · idle CPU ${idle_permille}‰ · RSS ${rss_mb} MB"
    status=$("$bundle/usr/bin/kusanagi-shell" msg scripts-status)
    echo "scripts: $status"
    fail=0
    [ "$startup_ms" -lt 15000 ] || { echo "FAIL: startup took ${startup_ms} ms (budget 15000)"; fail=1; }
    [ "$idle_permille" -lt 30 ] || { echo "FAIL: idle CPU ${idle_permille}‰ (budget 30‰)"; fail=1; }
    [ "$rss_mb" -lt 400 ] || { echo "FAIL: RSS ${rss_mb} MB (budget 400)"; fail=1; }
    case "$status" in *'"name":"clock"'*'"error":""'*|*'"error":""'*'"name":"clock"'*) ;; *) echo "FAIL: the clock script didn't load cleanly"; fail=1 ;; esac
    exit "$fail"
  fi
  kill -0 "$shell_pid"
  sleep 0.2
done
exit 1
