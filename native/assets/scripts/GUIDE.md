# Writing your own Kusanagi bar

Everything on a Kusanagi bar — and any menu that drops out of it — can be your own code. A script is
one `.luau` file in `~/.config/kusanagi/modules/`. Save it and it reloads by itself; if it breaks, the
error shows right where it would have been drawn.

Scripts are written in [Luau](https://luau.org), a small, fast, typed version of Lua. If you've written
any JavaScript or Python you already know enough.

- [Your first widget in five minutes](#your-first-widget-in-five-minutes)
- [Three kinds of script](#three-kinds-of-script)
- [Drawing anything: the ui tree](#drawing-anything-the-ui-tree)
- [Menus](#menus)
- [A whole bar](#a-whole-bar)
- [Reacting to things](#reacting-to-things)
- [Running commands and talking to the shell](#running-commands-and-talking-to-the-shell)
- [Options](#options)
- [Keeping data](#keeping-data)
- [Colours](#colours)
- [Autocomplete in your editor](#autocomplete-in-your-editor)
- [When something goes wrong](#when-something-goes-wrong)
- [Sharing scripts](#sharing-scripts)

The full list of every function and prop is in **API.md** (Settings → Scripts → API reference).

**Stable since 1.0.** Everything in the API reference keeps working in every Kusanagi 1.x release:
new versions only add. `kusanagi.apiVersion` is `"1.0"`.

---

## Your first widget in five minutes

```sh
kusanagi script new hello
```

(or Settings → Scripts → *Write your own* → type `hello` → Create). That writes
`~/.config/kusanagi/modules/hello.luau`, puts it on your bar and opens it:

```lua
--! widget
kusanagi.setUpdateInterval(1000) -- call update() once a second

function update()
  barWidget.setGlyph("sparkles")
  barWidget.setText(os.date("%H:%M"))
end

function onClick()
  kusanagi.notify("Hello", "You clicked me")
end
```

Change `"%H:%M"` to `"%H:%M:%S"` and save. The bar updates instantly. That's the whole loop.

- `--! widget` is the header: it says what kind of script this is.
- `update()` runs on the interval you set.
- `barWidget.setGlyph` takes any [Tabler icon](https://tabler.io/icons) name: `cpu`, `wifi`, `music`, …
- `onClick`, `onRightClick`, `onMiddleClick`, `onScroll` and `onHover` are called when you'd expect.

## Three kinds of script

The first `--!` line picks the kind:

| Header      | What it is                                         | How it's used                                               |
|-------------|----------------------------------------------------|-------------------------------------------------------------|
| `--! widget` | something on a bar                                 | Settings → Scripts → *Add to bar*, or `{ "type": "script", "name": "hello" }` in a bar |
| `--! menu`   | a panel that opens (from the bar, a key, anywhere) | `kusanagi.togglePanel("user/<name>:main")` or `kusanagi msg panel-toggle user/<name>:main` |
| `--! bar`    | a whole bar, drawn entirely by the script          | Settings → Scripts → *Use as my bar*, or `{ "position": "top", "size": 34, "script": "<name>" }` in `bars` |

Less common kinds: `service` (no UI, runs in the background), `desktop` (a desktop widget),
`launcher` (results in the app launcher), `shortcut`, `layer`.

More header lines set options for the kind, as `key = value`:

```lua
--! menu
--! width = 360
--! height = "content"   -- grow to fit what you draw…
--! max_height = 600     -- …up to this
```

Menu keys: `width`, `height` (a number, `"content"` or `"fill"`), `max_height`, `placement`
(`"attached"` to the bar or `"floating"`), `position`, `keyboard_focus` (`"on_demand"`, `"exclusive"`,
`"none"`), `dismiss_on_outside_click`, `layer` (`"top"`, `"overlay"`), `capture_keys`.

## Drawing anything: the ui tree

Text and a glyph are the quick way. For anything else, describe what you want as a tree and
hand it to `render`:

```lua
barWidget.render(ui.row({ gap = 6, align = "center" }, {
  ui.glyph({ name = "cpu", color = "primary" }),
  ui.graph({ values = history, width = 60, height = 16 }),
  ui.label({ text = "12%" }),
}))
```

Every `ui.*` takes a table of props and (for containers) a list of children. Call `render` again
whenever something changes — Kusanagi works out what actually changed and only redraws that, so
re-rendering every second is fine.

**Layout:** `ui.row`, `ui.column` (with `gap`, `padding`, `paddingH`, `paddingV`, `align`,
`justify`, `fill`, `radius`, `border`), `ui.box`, `ui.spacer({ flexGrow = 1 })`, `ui.scroll`,
`ui.separator`.

**Content:** `ui.label`, `ui.glyph`, `ui.image`, `ui.markdown`, `ui.graph`, `ui.progress`,
`ui.ring`.

**Controls:** `ui.button`, `ui.toggle`, `ui.slider`, `ui.input`, `ui.select`, `ui.segmented`,
`ui.colorPicker`.

Any container or button can take `onClick`, `onHover` and `tooltip`. Callbacks can be inline
functions:

```lua
ui.button({ text = "Lock", glyph = "lock", onClick = function() kusanagi.msg("session", "lock") end })
```

## Menus

```lua
--! menu
--! width = 320
--! height = "content"
--! max_height = 500

local count = 0

local function draw()
  panel.render(ui.column({ gap = 10, padding = 16 }, {
    ui.label({ text = "Counter", fontWeight = "bold", fontSize = 15 }),
    ui.button({ text = "Clicked " .. count .. " times", variant = "primary",
                onClick = function() count += 1; draw() end }),
    ui.button({ text = "Close", onClick = function() panel.close() end }),
  }))
end

function onOpen() draw() end
```

- `onOpen()` runs each time it opens; `onClose()` when it closes.
- `panel.setWantsSecondTicks(true)` calls `update()` every second while it's open (for live data).
- Open it from a widget with `kusanagi.togglePanel("user/counter:main")`, or bind a key in your
  compositor to `kusanagi msg panel-toggle user/counter:main`.

## A whole bar

With `--! bar` the script gets the bar's whole surface; the bar keeps its position, height,
screen and background. Use the width the bar gives you:

```lua
--! bar
kusanagi.setUpdateInterval(1000)

function update()
  barWidget.render(ui.row({ align = "center", paddingH = 10, width = barWidget.size() }, {
    ui.label({ text = "my bar" }),
    ui.spacer({ flexGrow = 1 }),
    ui.label({ text = os.date("%H:%M"), fontWeight = "bold" }),
    ui.spacer({ flexGrow = 1 }),
    ui.button({ glyph = "power", variant = "ghost",
                onClick = function() kusanagi.togglePanel("user/power-menu:main") end }),
  }))
end
```

`examples/my-bar.luau` is a complete one (launcher button, media, clock, CPU, RAM, power).

## Reacting to things

| Callback | When |
|---|---|
| `update()` | every `kusanagi.setUpdateInterval(ms)` (menus: every second after `panel.setWantsSecondTicks(true)`) |
| `onClick()`, `onRightClick()`, `onMiddleClick()` | clicks on a widget |
| `onScroll(axis, steps)` | wheel; `axis` is `"vertical"` or `"horizontal"`, `steps` is ±n |
| `onHover(hovered)` | the pointer enters or leaves |
| `onOpen()`, `onClose()` | a menu opens or closes |
| `onKey(key, pressed, isRepeat)` | keys a menu lists in `capture_keys` |
| `onIpc(event, payload)` | `kusanagi msg plugin user/<name>:main <bar> <event> [payload]` |
| `onConfigChanged()` | its options changed |
| `onFrameTick(dtMs)` | every frame, after `setNeedsFrameTick(true)` (animations) |
| `onExit()` | just before a reload or shutdown |

Live system data: `kusanagi.systemStats()` (CPU, RAM, swap, GPU, network), `kusanagi.mediaPlayer()`,
`kusanagi.outputs()`, `kusanagi.calendarEvents()`, `kusanagi.compositor.subscribe(...)` for
workspace/window events, `kusanagi.idle.watch(...)`, `kusanagi.nightlight.*`.

## Running commands and talking to the shell

```lua
-- anything `kusanagi msg` can do
kusanagi.msg("session", "lock")
kusanagi.msg("media", "toggle")
kusanagi.msg("panel-toggle", "launcher")

-- run a program and use its output (never blocks the bar)
kusanagi.runAsync({ "curl", "-s", "wttr.in/?format=%t" }, function(r)
  if r.exitCode == 0 then temperature = r.stdout end
end)

-- fire and forget
kusanagi.runAsync("pavucontrol")

-- HTTP without curl
kusanagi.http({ url = "https://api.example.com/x" }, function(r)
  if r.ok then data = kusanagi.json.decode(r.body) end
end)
```

`kusanagi msg --help` (in a terminal) lists every command.

## Options

Keys you put on a script where it's used reach it through `kusanagi.options()`:

```json
{ "type": "script", "name": "weather", "city": "Lisbon", "units": "metric" }
```

```lua
local opts = kusanagi.options()
local city = opts.city or "London"
```

So one script can be used several times with different settings.

## Keeping data

`kusanagi.state.set(key, value)` / `kusanagi.state.get(key)` survive reloads and restarts.
`kusanagi.pluginDataDir()` is a folder that's yours for bigger files (`readFile`, `writeFile`,
`listDir`, …).

## Colours

Anywhere a colour goes you can use a role from the current palette, so your script follows the
wallpaper and theme like the rest of Kusanagi:

`primary`, `on_primary`, `secondary`, `tertiary`, `error`, `surface`, `surface_container`,
`on_surface`, `on_surface_variant`, `outline`, `outline_variant`, …

Add an alpha with a slash (`"primary/0.4"`), or use hex (`"#e8505b"`). `kusanagi.getColor("primary")`
gives you the current hex.

## Autocomplete in your editor

```sh
kusanagi script editor
```

(or Settings → Scripts → *Set up autocomplete*) writes the type definitions and editor settings into
your scripts folder. Then:

- **VS Code / VSCodium:** install *Luau Language Server* (JohnnyMorganz.luau-lsp) and open
  `~/.config/kusanagi/modules`.
- **Neovim:** `require('lspconfig').luau_lsp.setup({ cmd = { 'luau-lsp', 'lsp',
  '--definitions=' .. vim.fn.expand('~/.config/kusanagi/modules/.kusanagi/kusanagi.d.luau') } })`
- **Helix, Zed, others:** run `luau-lsp lsp --definitions=~/.config/kusanagi/modules/.kusanagi/kusanagi.d.luau`.

You get completion for every `ui.*`, `barWidget.*`, `panel.*` and `kusanagi.*` call, hover docs, and
red squiggles for typos in prop names.

## When something goes wrong

- A script that throws shows **⚠ name** on the bar (the message is in its tooltip), or an error card
  in its menu. Fix the file and save; it comes back by itself.
- Settings → Scripts lists every script with its current error.
- `kusanagi script log` shows the script lines from the shell's log.
- A script that keeps failing is paused until you save it again; one that hogs the CPU (an endless
  loop) is stopped and you get a notification.
- If the shell itself crashes three times in a minute, it comes back in **safe mode**: no scripts
  or plugins, and the plain bar. Undo what you changed, then press *Restart normally* in
  Settings → Overview (or run `kusanagi restart`).
- A typo in `settings.json` doesn't break anything: Kusanagi keeps running on the last copy that
  worked (`settings.json.last-good`), and Settings → Overview shows the line to fix.

## Sharing scripts

A script is just a file — send it, put it in a gist, keep your modules folder in your dotfiles.
`kusanagi look export <name>` also bundles the scripts your bar uses into the look file, so sharing
a look shares its bar too.

## Commands

```
kusanagi script new <name> [--widget|--menu|--bar]   start a script from a template
kusanagi script list                                 your scripts
kusanagi script examples [name…|--all]               list or copy the examples
kusanagi script editor                               set up autocomplete
kusanagi script open <name>                          open one in your editor
kusanagi script log                                  recent script messages
kusanagi script docs                                 this guide
```
