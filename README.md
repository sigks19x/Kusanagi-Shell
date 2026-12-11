<p align="center"><img src="assets/logo.svg" width="120" alt="Kusanagi"></p>

<h1 align="center">Kusanagi 草薙</h1>

<p align="center">
  <b>A native desktop shell for Wayland, written in C++.</b><br>
  Bar, launcher, control center, wallpapers, notifications, lock and login screens, and a Settings
  app for all of it. Build your own bar in Luau. Share your whole setup as one file.
</p>

<p align="center">
  <a href="#install">Install</a> ·
  <a href="docs/s9wm.md">With s9wm</a> ·
  <a href="native/assets/scripts/GUIDE.md">Write your own bar</a> ·
  <a href="docs/bar.md">Bar guide</a> ·
  <a href="docs/install.md">Install guide</a> ·
  <a href="CHANGELOG.md">Changelog</a>
</p>

![Kusanagi on s9wm](docs/screenshots/desktop.jpg)

## Kusanagi + s9wm

Kusanagi is the desktop; **[s9wm](https://github.com/sigks19x/s9wm)** is the window manager it's
made for. They're developed together, and each knows about the other: your tags show up in the
bar, the gap and border sliders in Settings drive s9wm live, window borders take their colours
from your wallpaper, and game mode hands off to s9wm, which pauses its effects and turns on
VRR for the game's monitor.

Kusanagi also runs on Hyprland, niri, sway, labwc, MangoWM, KDE Plasma and dwl. Your compositor
runs the session, and Kusanagi provides the desktop around it. s9wm is where everything fits.
**[Setting up Kusanagi on s9wm →](docs/s9wm.md)**

![Three tiled terminals on s9wm with a Luau bar script, frame stats and the s9wm config](docs/screenshots/workflow.jpg)

## What's in it

<table>
<tr>
<td width="50%"><img src="docs/screenshots/launcher.jpg" alt="Launcher"></td>
<td width="50%"><img src="docs/screenshots/control-center.jpg" alt="Control center"></td>
</tr>
<tr>
<td><b>Launcher.</b> Apps, files, maths, emoji, web search and shell commands. <code>=</code> calculates,
<code>&gt;</code> runs, <code>:</code> emoji, <code>/</code> files, <code>?</code> the web. Opens in about 4 ms.</td>
<td><b>Control center.</b> Volume per app and device, network, Bluetooth, brightness (laptops and
DDC/CI monitors), night light, do not disturb, recording, game mode, system stats.</td>
</tr>
<tr>
<td><img src="docs/screenshots/settings-appearance.jpg" alt="Settings: Appearance"></td>
<td><img src="docs/screenshots/settings-bar.jpg" alt="Settings: Bar"></td>
</tr>
<tr>
<td><b>Settings, not config files.</b> Themes, accent colours, fonts, corner radius, motion and a
live preview. Everything is in <code>~/.config/kusanagi/settings.json</code> if you prefer a text editor.</td>
<td><b>Any bar you want.</b> Any edge, several bars, floating islands or full width, templates,
drag-and-drop modules and a live layout editor.</td>
</tr>
</table>

And also:

- **Wallpapers that theme everything.** Pick a wallpaper and the whole desktop takes its
  colours, as do GTK, Qt, KDE apps, Firefox, LibreWolf, VS Code, Neovim, Helix, Emacs, btop,
  cava, Starship, your terminal (foot, kitty, Alacritty, Ghostty, WezTerm) and s9wm's window borders.
  Untick an app and it goes back to how it was.
- **Notifications, clipboard history, screenshots, colour picker, screen recording** (replay
  buffer and streaming too), polkit prompts in the same style.
- **Lock screen and greetd login screen** with six designs, idle handling (lock, screen off,
  suspend) that video and games hold off.
- **Game mode** for fullscreen games: effects off, Feral GameMode on, VRR on s9wm.
- **Package updates** in the bar for xbps, pacman, apt, dnf, zypper, apk and Flatpak.
- **Keyboard all the way:** every panel and Settings page works without a mouse.
- **Readable at any size:** one slider scales the bar and popups, and a high-contrast mode is built in.

<p align="center"><img src="docs/screenshots/power-menu.jpg" width="70%" alt="Power menu"></p>

## Write your own bar

Every widget on the bar, and any menu that drops out of it, can be your own code: one
[Luau](https://luau.org) file in `~/.config/kusanagi/modules/`. Save it and it reloads; if it
breaks, the error shows where the widget would have been.

```lua
--! widget
kusanagi.setUpdateInterval(1000)

local history = {}

function update()
  local usage = kusanagi.systemStats().cpu.usagePercent or 0
  table.insert(history, usage / 100)
  if #history > 40 then table.remove(history, 1) end

  barWidget.render(ui.row({ gap = 6, align = "center" }, {
    ui.glyph({ name = "cpu", color = usage > 80 and "error" or "primary" }),
    ui.graph({ values = history, width = 60, height = 16, fillOpacity = 0.25 }),
    ui.label({ text = string.format("%2d%%", usage) }),
  }))
end

function onClick()
  kusanagi.runAsync({ "foot", "-e", "btop" })
end
```

That's a live CPU graph in the bar that opens btop when clicked.

```sh
kusanagi script new my-widget          # start from a template (--widget, --menu or --bar)
kusanagi script examples               # clock, CPU graph, media, power menu, a whole bar
kusanagi script editor                 # autocomplete and type checking in your editor
```

The [scripting guide](native/assets/scripts/GUIDE.md) goes from a first widget to a whole bar,
and the [API reference](native/assets/scripts/API.md) lists every function. The API is stable
from 1.0: new versions only add to it.

## Share your setup in one file

```sh
kusanagi look export my-setup --wallpaper     # ~/kusanagi-looks/my-setup.kusanagi
kusanagi look import my-setup.kusanagi
```

A look holds your colours, bar layout, the scripts your bars use and, with `--wallpaper`, the
wallpaper itself. Looks that run commands ask before importing. Built-in presets:
`kusanagi preset list`.

## Fast and light

Kusanagi is a single native binary with its own OpenGL ES renderer. There's no QML, no web view
and no JavaScript.

- Panels are prepared in the background after startup, so the first open is as fast as every
  other one (launcher: 105 ms → 4 ms).
- Wallpapers are uploaded at screen size and cropped to what's visible: a 12800×4000 panorama on
  two monitors takes 92 MiB of video memory instead of 118.
- Script widgets pause while their screen is off or covered by a fullscreen window.
- Bars with an opaque background tell the compositor so, which then skips drawing what's behind them.

## Install

The portable download is `kusanagi-<version>-linux-x86_64.tar.xz` on the
[releases page](https://github.com/sigks19x/Kusanagi-Shell/releases). Extract it somewhere you want
to keep it, then:

```sh
./install
./kusanagi
```

`install` adds links in `~/.local/bin`; it needs no root and installs no system packages. The
first launch walks you through compositor autostart, keybinds and appearance. The bundle
targets x86_64 Linux with glibc 2.39 or newer and working EGL/GLES drivers.

From source:

```sh
git clone https://github.com/sigks19x/Kusanagi-Shell.git
cd Kusanagi-Shell
./install.sh            # shows its plan first; --dry-run only previews
```

The [installation guide](docs/install.md) covers requirements, checksums, updates and removal.
On s9wm, follow [Kusanagi on s9wm](docs/s9wm.md) as well.

## Everyday commands

```sh
kusanagi                     # start (does nothing if it's running)
kusanagi restart | stop
kusanagi settings [page]
kusanagi msg panel-toggle launcher
kusanagi preset list
kusanagi doctor              # what's missing and how to install it on your distro
kusanagi log -f
kusanagi completions zsh > ~/.zfunc/_kusanagi
```

If a broken setting or script crashes the shell, Kusanagi restarts in safe mode (plain bar, no
scripts) and tells you why. Your last working settings are kept as `settings.json.last-good`.

## Working on it

The shell is in `native/` (C++23, Meson); `bin/kusanagi` is the command that starts and
controls it, and `lib/` and `scripts/` hold the system helpers.

[Build notes](native/BUILDING.md) · [Architecture](docs/native.md) · [Settings internals](docs/native-settings.md) ·
[Contributing](CONTRIBUTING.md) · [Packaging](packaging/README.md)

## License

MIT, see [LICENSE](LICENSE). Bundled code and libraries keep their own licenses; see the
[third-party notices](native/THIRD_PARTY_LICENSES).
