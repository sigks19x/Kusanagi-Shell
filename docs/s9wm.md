# Kusanagi on s9wm

[s9wm](https://github.com/sigks19x/s9wm) is the compositor Kusanagi is developed and tested on.
Kusanagi draws the desktop (bar, launcher, panels, wallpaper, lock and login screens) and
s9wm manages the windows. Kusanagi runs on other compositors as well (see the
[install guide](install.md)), but this is the pairing where every feature has a matching
piece on the other side.

## What works together

| Feature | Kusanagi | s9wm |
|---|---|---|
| Workspaces | The bar's workspace widget shows s9wm's tags, with their windows, live | Tags exported over `ext-workspace` and its IPC |
| Gaps and borders | Settings → Display → Windows: sliders that apply as you drag | Applied with `s9msg dispatch setoption` and saved to `~/.config/s9wm/config.conf` |
| Colours | Settings → Appearance → Other apps → **s9wm window borders** | Border, focus, urgent, group and tab bar colours follow your wallpaper |
| Game mode | Settings → Game mode: turns on for fullscreen games, by hand, or for listed apps | Suspends blur, shadows and animations itself and restores your exact values afterwards |
| Variable refresh rate | Settings → Game mode → **Variable refresh rate** (shown only on s9wm) | `gamemode_vrr`: adaptive sync on the game's monitor only, while it's fullscreen |
| Login | Kusanagi's greetd login screen lists the **s9wm** session | `s9wm-session` starts it, sourcing `~/.config/s9wm/env` and logging to `~/.local/state/s9wm/session.log` |
| Panels and menus | Layer surfaces named `kusanagi-*` | Layer rules keep them sharp (no blur, no open animation, Kusanagi animates them itself) |
| Health check | `kusanagi doctor` reports `compositor: s9wm` | — |

## Setting it up

1. **Install both.** s9wm from [its repository](https://github.com/sigks19x/s9wm#install), then
   Kusanagi as described in the [README](../README.md#install).

2. **Add Kusanagi to your s9wm config.** s9wm ships the integration file as
   [`examples/kusanagi.conf`](https://github.com/sigks19x/s9wm/blob/main/examples/kusanagi.conf):

   ```sh
   curl -o ~/.config/s9wm/kusanagi.conf \
     https://raw.githubusercontent.com/sigks19x/s9wm/main/examples/kusanagi.conf
   ```

   Then source it at the end of `~/.config/s9wm/config.conf`:

   ```ini
   source=~/.config/s9wm/kusanagi.conf
   ```

   That file starts Kusanagi, adds the layer rules and binds:

   | Keys | Action |
   |---|---|
   | <kbd>Super</kbd> <kbd>Space</kbd> | Launcher |
   | <kbd>Super</kbd> <kbd>A</kbd> | Wallpapers |
   | <kbd>Super</kbd> <kbd>V</kbd> | Clipboard history |
   | <kbd>Super</kbd> <kbd>N</kbd> | Notifications |
   | <kbd>Super</kbd> <kbd>I</kbd> | Settings |
   | <kbd>Super</kbd> <kbd>L</kbd> | Lock |
   | <kbd>Super</kbd> <kbd>G</kbd> | Game mode |
   | <kbd>Super</kbd> <kbd>`</kbd> | Power menu |
   | <kbd>Print</kbd> / <kbd>Super</kbd> <kbd>Shift</kbd> <kbd>S</kbd> | Screenshot, full or region |
   | <kbd>Super</kbd> <kbd>Shift</kbd> <kbd>C</kbd> | Colour picker |
   | Media and brightness keys | Volume, mic, playback, brightness (also on the lock screen) |

3. **Colours.** Open Settings → Appearance → Other apps and tick **s9wm window borders**. Kusanagi
   writes `~/.config/s9wm/kusanagi-colors.conf`, sources it from your config and reloads
   s9wm. Every wallpaper or palette change updates it. Turning it off removes both again.

4. **Log in.** Choose **s9wm** in Kusanagi's login screen (`kusanagi greeter install`) or any
   display manager, or run `s9wm-session` from a TTY.

## Gaming setup

With game mode on, Kusanagi hands the effects to s9wm: s9wm already knows which window is the
game, so it pauses blur, shadows and animations, caps the other monitors to 30 fps and draws the
game's monitor at full speed. Kusanagi adds Feral GameMode (`gamemoded`) if it's installed.

Useful s9wm additions in `~/.config/s9wm/config.conf`:

```ini
gamemode_vrr=1                                        # or the switch in Kusanagi's Settings
window_rule=game_resolution:1920x1080,app_id:steam_app_.*  # render at 1080p, scale to the screen
window_rule=max_render_time:4,app_id:cs2              # lower input latency for one game
```

`s9msg get scanout` tells you whether a fullscreen game is on the direct-scanout path and, if
not, what's blocking it. See [s9wm's performance guide](https://github.com/sigks19x/s9wm/blob/main/docs/performance.md).

## Troubleshooting

- **The bar doesn't start.** `kusanagi log -f` shows why; `kusanagi doctor` checks the session.
  If s9wm didn't start Kusanagi, check that `source=~/.config/s9wm/kusanagi.conf` is in your config
  and that `s9wm -p` reports no errors.
- **Panels are blurred or slide in twice.** The `layer_rule` lines from `kusanagi.conf` are missing.
- **Border colours don't change.** Tick **s9wm window borders** in Settings → Appearance → Other apps, and
  make sure nothing later in your config sets `focus_color`/`border_color` again.
- **The VRR switch is missing.** It only shows when Kusanagi runs on s9wm
  (`S9WM_INSTANCE_SIGNATURE` is set in the session).
