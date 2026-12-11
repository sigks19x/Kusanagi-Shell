# Kusanagi scripting API reference

Generated from `kusanagi.d.luau` (the file your editor's autocomplete reads). For a walk-through, read GUIDE.md.

## Contents

- [colours](#colours)
- [UI tree](#ui-tree)
- [a bar widget (`--! widget`)](#a-bar-widget----widget)
- [a menu (`--! menu`)](#a-menu----menu)
- [data shapes](#data-shapes)
- [kusanagi.*](#kusanagi)
- [callbacks you can define](#callbacks-you-can-define)

## colours

A colour is a palette role ("primary", "on_surface", "surface_container", "error", ...), optionally with an alpha ("primary/0.5"), or a hex string ("#e8505b", "#e8505b80").

### type `Color`

```lua
export type Color = string
```

## UI tree

### type `Node`

```lua
export type Node = { type: string, props: { [string]: any }, children: { Node } }
```

### type `Common`

```lua
export type Common = {
	width: number?, height: number?, flexGrow: number?, opacity: number?, visible: boolean?,
	key: string?, -- stable identity for a child in a list
}
```

### type `Pointer`

```lua
export type Pointer = {
	onClick: (() -> ())?, onHover: ((hovered: boolean) -> ())?, tooltip: string?,
}
```

### type `Layout`

```lua
export type Layout = Common & Pointer & {
	gap: number?, padding: number?, paddingH: number?, paddingV: number?,
	align: ("start" | "center" | "end" | "stretch")?,
	justify: ("start" | "center" | "end" | "space_between")?,
	fill: Color?, radius: number?, border: Color?, borderWidth: number?,
	minWidth: number?, minHeight: number?, clip: boolean?,
}
```

### type `LabelProps`

```lua
export type LabelProps = Common & {
	text: string, fontSize: number?, color: Color?, fontWeight: ("normal" | "medium" | "bold" | number)?,
	maxWidth: number?, maxLines: number?, textAlign: ("start" | "center" | "end")?, fontFamily: string?,
	shadow: boolean?,
}
```

### type `GlyphProps`

```lua
export type GlyphProps = Common & { name: string, size: number?, color: Color? }
```

### type `ImageProps`

```lua
export type ImageProps = Common & Pointer & {
	path: string, radius: number?, fit: ("contain" | "cover" | "fill")?, border: Color?, borderWidth: number?,
}
```

### type `ButtonProps`

```lua
export type ButtonProps = Common & {
	text: string?, glyph: string?, fontSize: number?, glyphSize: number?,
	variant: ("default" | "primary" | "secondary" | "destructive" | "outline" | "ghost")?,
	contentAlign: ("start" | "center" | "end")?, enabled: boolean?, selected: boolean?,
	onClick: (() -> ())?, onRightClick: (() -> ())?, onHover: ((hovered: boolean) -> ())?,
	tooltip: string?, controlSize: ("small" | "medium" | "large")?,
}
```

### type `SliderProps`

```lua
export type SliderProps = Common & {
	min: number?, max: number?, step: number?, value: number, enabled: boolean?,
	onChange: ((value: number) -> ())?, onDragEnd: ((value: number) -> ())?,
}
```

### type `ToggleProps`

```lua
export type ToggleProps = Common & { checked: boolean, enabled: boolean?, onChange: ((checked: boolean) -> ())? }
```

### type `InputProps`

```lua
export type InputProps = Common & {
	value: string?, placeholder: string?, fontSize: number?, enabled: boolean?, password: boolean?,
	multiline: boolean?, focus: boolean?, submitOnEnter: boolean?, frameVisible: boolean?,
	onChange: ((text: string) -> ())?, onSubmit: ((text: string) -> ())?,
}
```

### type `SelectProps`

```lua
export type SelectProps = Common & {
	options: { string }, selectedIndex: number?, enabled: boolean?, placeholder: string?,
	onChange: ((index: number) -> ())?,
}
```

### type `SegmentedProps`

```lua
export type SegmentedProps = Common & { options: { string }, selectedIndex: number?, enabled: boolean?, onChange: ((index: number) -> ())? }
```

### type `GraphProps`

```lua
export type GraphProps = Common & {
	values: { number }, -- 0..1
	values2: { number }?, color: Color?, color2: Color?, lineWidth: number?, fillOpacity: number?,
}
```

### type `ProgressProps`

```lua
export type ProgressProps = Common & { progress: number, fill: Color?, track: Color?, radius: number? }
```

### type `RingProps`

```lua
export type RingProps = Common & { progress: number, fill: Color?, track: Color?, thickness: number? }
```

### type `SeparatorProps`

```lua
export type SeparatorProps = Common & { thickness: number?, color: Color?, spacing: number?, orientation: ("horizontal" | "vertical")? }
```

### type `ScrollProps`

```lua
export type ScrollProps = Layout & { stickToBottom: boolean?, onScroll: ((offset: number) -> ())? }
```

### `ui`

#### `ui.column`

```lua
ui.column: (props: Layout?, children: { Node }?) -> Node
```

#### `ui.row`

```lua
ui.row: (props: Layout?, children: { Node }?) -> Node
```

#### `ui.box`

```lua
ui.box: (props: (Common & Pointer & { fill: Color?, radius: number?, border: Color?, borderWidth: number?, softness: number? })?) -> Node
```

#### `ui.label`

```lua
ui.label: (props: LabelProps) -> Node
```

#### `ui.glyph`

```lua
ui.glyph: (props: GlyphProps) -> Node
```

#### `ui.image`

```lua
ui.image: (props: ImageProps) -> Node
```

#### `ui.button`

```lua
ui.button: (props: ButtonProps) -> Node
```

#### `ui.slider`

```lua
ui.slider: (props: SliderProps) -> Node
```

#### `ui.toggle`

```lua
ui.toggle: (props: ToggleProps) -> Node
```

#### `ui.input`

```lua
ui.input: (props: InputProps) -> Node
```

#### `ui.select`

```lua
ui.select: (props: SelectProps) -> Node
```

#### `ui.segmented`

```lua
ui.segmented: (props: SegmentedProps) -> Node
```

#### `ui.graph`

```lua
ui.graph: (props: GraphProps) -> Node
```

#### `ui.progress`

```lua
ui.progress: (props: ProgressProps) -> Node
```

#### `ui.ring`

```lua
ui.ring: (props: RingProps) -> Node
```

#### `ui.separator`

```lua
ui.separator: (props: SeparatorProps?) -> Node
```

#### `ui.spacer`

```lua
ui.spacer: (props: Common?) -> Node
```

#### `ui.scroll`

```lua
ui.scroll: (props: ScrollProps?, children: { Node }?) -> Node
```

#### `ui.markdown`

```lua
ui.markdown: (props: Common & { text: string }) -> Node
```

#### `ui.fillLabel`

```lua
ui.fillLabel: (props: LabelProps & { fillColor: Color?, fillProgress: number? }) -> Node
```

#### `ui.colorPicker`

```lua
ui.colorPicker: (props: Common & { value: string?, alpha: boolean?, onChange: ((hex: string) -> ())? }) -> Node
```

#### `ui.dragSource`

```lua
ui.dragSource: (props: Layout & { dragType: string, payload: string, enabled: boolean? }, children: { Node }?) -> Node
```

#### `ui.dropZone`

```lua
ui.dropZone: (props: Layout & { accepts: { string }, onDrop: ((payload: string) -> ())? }, children: { Node }?) -> Node
```

## a bar widget (`--! widget`)

### `barWidget`

#### `barWidget.setText`

```lua
barWidget.setText: (text: string) -> ()
```

Text mode: the label next to the glyph.

#### `barWidget.setGlyph`

```lua
barWidget.setGlyph: (name: string) -> ()
```

Text mode: a Tabler icon name ("cpu", "clock", "player-play", ...).

#### `barWidget.setImage`

```lua
barWidget.setImage: (path: string) -> ()
```

#### `barWidget.setTooltip`

```lua
barWidget.setTooltip: (text: string) -> ()
```

#### `barWidget.clearTooltip`

```lua
barWidget.clearTooltip: () -> ()
```

#### `barWidget.setFont`

```lua
barWidget.setFont: (family: string) -> ()
```

#### `barWidget.setColor`

```lua
barWidget.setColor: (color: Color) -> ()
```

#### `barWidget.setGlyphColor`

```lua
barWidget.setGlyphColor: (color: Color) -> ()
```

#### `barWidget.setVisible`

```lua
barWidget.setVisible: (visible: boolean) -> ()
```

#### `barWidget.render`

```lua
barWidget.render: (tree: Node) -> ()
```

Draw anything instead of glyph + text.

#### `barWidget.isVertical`

```lua
barWidget.isVertical: () -> boolean
```

#### `barWidget.size`

```lua
barWidget.size: () -> (number, number)
```

Width and height in logical pixels.

#### `barWidget.outputName`

```lua
barWidget.outputName: () -> string?
```

## a menu (`--! menu`)

### `panel`

#### `panel.render`

```lua
panel.render: (tree: Node) -> ()
```

#### `panel.close`

```lua
panel.close: () -> ()
```

#### `panel.openContextMenu`

```lua
panel.openContextMenu: (items: { { label: string, action: string } }) -> ()
```

#### `panel.setWantsSecondTicks`

```lua
panel.setWantsSecondTicks: (wants: boolean) -> ()
```

Call update() every second while the menu is open.

#### `panel.setNeedsFrameTick`

```lua
panel.setNeedsFrameTick: (needs: boolean) -> ()
```

Call onFrameTick() every frame while open (animations).

### `desktopWidget`

#### `desktopWidget.render`

```lua
desktopWidget.render: (tree: Node) -> ()
```

#### `desktopWidget.setWantsSecondTicks`

```lua
desktopWidget.setWantsSecondTicks: (wants: boolean) -> ()
```

#### `desktopWidget.setNeedsFrameTick`

```lua
desktopWidget.setNeedsFrameTick: (needs: boolean) -> ()
```

#### `desktopWidget.setVisible`

```lua
desktopWidget.setVisible: (visible: boolean) -> ()
```

## data shapes

### type `Stats`

```lua
export type Stats = {
	cpu: { usagePercent: number, tempC: number?, freqMhz: number?, maxFreqMhz: number? },
	ram: { usagePercent: number?, usedMb: number, totalMb: number },
	swap: { usedMb: number, totalMb: number },
	gpu: { usagePercent: number?, tempC: number?, vramUsedBytes: number?, vramTotalBytes: number? }?,
	net: { rxBytesPerSec: number, txBytesPerSec: number },
	interfaces: { [string]: { rxBytesPerSec: number, txBytesPerSec: number } },
	loadAvg: { number },
	sampledAtMs: number,
}
```

### type `Player`

```lua
export type Player = {
	busName: string, identity: string?, desktopEntry: string?,
	status: "Playing" | "Paused" | "Stopped",
	trackId: string?, title: string?, artists: { string }?, album: string?, url: string?, artUrl: string?,
	positionMs: number?, lengthMs: number?, rate: number?,
}
```

### type `ProcessResult`

```lua
export type ProcessResult = {
	exitCode: number, stdout: string, stderr: string, timedOut: boolean,
	stdoutTruncated: boolean, stderrTruncated: boolean,
}
```

### type `HttpResult`

```lua
export type HttpResult = { ok: boolean, status: number, body: string }
```

## kusanagi.*

### `kusanagi`

#### `kusanagi.apiVersion`

```lua
kusanagi.apiVersion: string
```

"1.0". Scripts written for 1.0 keep working in every 1.x: later versions only add.

#### `kusanagi.setUpdateInterval`

```lua
kusanagi.setUpdateInterval: (ms: number) -> ()
```

How often update() runs, in milliseconds.

#### `kusanagi.options`

```lua
kusanagi.options: () -> { [string]: any }
```

The keys set on this script where it is used (e.g. its bar entry), as a table.

#### `kusanagi.msg`

```lua
kusanagi.msg: (...string) -> ()
```

Run anything `kusanagi msg` can: kusanagi.msg("session", "lock"), kusanagi.msg("media", "toggle").

#### `kusanagi.togglePanel`

```lua
kusanagi.togglePanel: (panelId: string) -> ()
```

#### `kusanagi.openSettings`

```lua
kusanagi.openSettings: () -> ()
```

#### `kusanagi.log`

```lua
kusanagi.log: (message: string) -> ()
```

#### `kusanagi.notify`

```lua
kusanagi.notify: (title: string, body: string?) -> ()
```

#### `kusanagi.notifyError`

```lua
kusanagi.notifyError: (title: string, body: string?) -> ()
```

#### `kusanagi.runAsync`

```lua
kusanagi.runAsync: (command: string | { string }, callback: ((result: ProcessResult) -> ())?, timeoutMs: number?) -> boolean
```

Run a command. A string runs through /bin/sh; a table is argv. Without a callback it is fire-and-forget.

#### `kusanagi.runStream`

```lua
kusanagi.runStream: (command: string | { string }, onLine: (line: string) -> (), timeoutMs: number?) -> any
```

Stream a long-running command's output line by line.

#### `kusanagi.runInTerminal`

```lua
kusanagi.runInTerminal: (command: string) -> ()
```

#### `kusanagi.commandExists`

```lua
kusanagi.commandExists: (name: string) -> boolean
```

#### `kusanagi.systemStats`

```lua
kusanagi.systemStats: () -> Stats
```

#### `kusanagi.cpuCores`

```lua
kusanagi.cpuCores: () -> { any }
```

#### `kusanagi.diskMounts`

```lua
kusanagi.diskMounts: () -> { any }
```

#### `kusanagi.diskStats`

```lua
kusanagi.diskStats: (mount: string) -> any
```

#### `kusanagi.setGpuMonitoring`

```lua
kusanagi.setGpuMonitoring: (enabled: boolean) -> ()
```

#### `kusanagi.mediaPlayer`

```lua
kusanagi.mediaPlayer: () -> Player?
```

#### `kusanagi.outputs`

```lua
kusanagi.outputs: () -> { { name: string, description: string, x: number, y: number, width: number, height: number, pixelWidth: number, pixelHeight: number, scale: number, focused: boolean } }
```

#### `kusanagi.focusedOutputName`

```lua
kusanagi.focusedOutputName: () -> string?
```

#### `kusanagi.nowMs`

```lua
kusanagi.nowMs: () -> number
```

#### `kusanagi.getColor`

```lua
kusanagi.getColor: (role: string) -> string?
```

#### `kusanagi.isDarkMode`

```lua
kusanagi.isDarkMode: () -> boolean
```

#### `kusanagi.wallpaperPath`

```lua
kusanagi.wallpaperPath: (output: string) -> string?
```

#### `kusanagi.setWallpaper`

```lua
kusanagi.setWallpaper: (output: string, path: string) -> ()
```

#### `kusanagi.wallpaperDirectory`

```lua
kusanagi.wallpaperDirectory: () -> string
```

#### `kusanagi.appIconPath`

```lua
kusanagi.appIconPath: (appId: string, size: number?) -> string?
```

#### `kusanagi.http`

```lua
kusanagi.http: (request: { url: string, method: string?, body: string?, headers: { [string]: string }? }, callback: (result: HttpResult) -> ()) -> boolean
```

#### `kusanagi.httpStream`

```lua
kusanagi.httpStream: (request: { url: string, method: string?, body: string?, headers: { [string]: string }? }, onChunk: (chunk: string) -> (), onDone: (result: HttpResult) -> ()) -> { stop: () -> () }
```

#### `kusanagi.download`

```lua
kusanagi.download: (url: string, path: string, callback: (ok: boolean) -> ()) -> boolean
```

#### `kusanagi.readFile`

```lua
kusanagi.readFile: (path: string) -> string?
```

#### `kusanagi.readFileAsync`

```lua
kusanagi.readFileAsync: (path: string, callback: (text: string?) -> ()) -> ()
```

#### `kusanagi.writeFile`

```lua
kusanagi.writeFile: (path: string, text: string) -> boolean
```

#### `kusanagi.fileExists`

```lua
kusanagi.fileExists: (path: string) -> boolean
```

#### `kusanagi.fileInfo`

```lua
kusanagi.fileInfo: (path: string) -> { size: number, mtime: number, isDir: boolean }?
```

#### `kusanagi.listDir`

```lua
kusanagi.listDir: (path: string) -> { string }
```

#### `kusanagi.mkdirAll`

```lua
kusanagi.mkdirAll: (path: string) -> boolean
```

#### `kusanagi.removeFile`

```lua
kusanagi.removeFile: (path: string) -> boolean
```

#### `kusanagi.renameFile`

```lua
kusanagi.renameFile: (from: string, to: string) -> boolean
```

#### `kusanagi.expandPath`

```lua
kusanagi.expandPath: (path: string) -> string
```

#### `kusanagi.pluginDir`

```lua
kusanagi.pluginDir: () -> string
```

#### `kusanagi.pluginDataDir`

```lua
kusanagi.pluginDataDir: () -> string
```

#### `kusanagi.openPath`

```lua
kusanagi.openPath: (path: string) -> ()
```

#### `kusanagi.revealPath`

```lua
kusanagi.revealPath: (path: string) -> ()
```

#### `kusanagi.getenv`

```lua
kusanagi.getenv: (name: string) -> string?
```

#### `kusanagi.copyToClipboard`

```lua
kusanagi.copyToClipboard: (mime: string, data: string) -> ()
```

#### `kusanagi.clipboardText`

```lua
kusanagi.clipboardText: () -> string?
```

#### `kusanagi.calendarEvents`

```lua
kusanagi.calendarEvents: () -> { any }
```

#### `kusanagi.formatTime`

```lua
kusanagi.formatTime: (format: string, epochSeconds: number, timezone: string) -> string
```

#### `kusanagi.timeFormat`

```lua
kusanagi.timeFormat: () -> string
```

#### `kusanagi.dateFormat`

```lua
kusanagi.dateFormat: () -> string
```

#### `kusanagi.fuzzyScore`

```lua
kusanagi.fuzzyScore: (query: string, text: string) -> number
```

#### `kusanagi.getConfig`

```lua
kusanagi.getConfig: (key: string) -> any
```

#### `kusanagi.getSetting`

```lua
kusanagi.getSetting: (path: string) -> any
```

#### `kusanagi.tr`

```lua
kusanagi.tr: (key: string, vars: { [string]: any }?) -> string
```

Translate a key from the plugin's translations (multi-file plugins); trp picks a plural form.

#### `kusanagi.trp`

```lua
kusanagi.trp: (key: string, count: number, vars: { [string]: any }?) -> string
```

#### `kusanagi.isValidTimezone`

```lua
kusanagi.isValidTimezone: (timezone: string) -> boolean
```

#### `kusanagi.loadFont`

```lua
kusanagi.loadFont: (path: string) -> string?
```

Load a font file so labels can use its family.

#### `kusanagi.openColorPicker`

```lua
kusanagi.openColorPicker: (initialHex: string, callback: (hex: string?) -> ()) -> ()
```

#### `kusanagi.processMatches`

```lua
kusanagi.processMatches: (predicate: (process: { [string]: any }) -> boolean) -> boolean
```

#### `kusanagi.flatpakAppInstalled`

```lua
kusanagi.flatpakAppInstalled: (appId: string) -> boolean
```

#### `kusanagi.portalAvailable`

```lua
kusanagi.portalAvailable: () -> boolean
```

#### `kusanagi.setWallpaperEnabled`

```lua
kusanagi.setWallpaperEnabled: (output: string, enabled: boolean) -> ()
```

#### `kusanagi.setWallpaperMask`

```lua
kusanagi.setWallpaperMask: (output: string, mask: { [string]: any }?) -> ()
```

Layers (`--! layer`): full-screen or edge surfaces drawn by the script.

#### `kusanagi.layer.show`

```lua
kusanagi.layer.show: (entryId: string?) -> ()
```

#### `kusanagi.layer.hide`

```lua
kusanagi.layer.hide: (entryId: string?) -> ()
```

#### `kusanagi.layer.configure`

```lua
kusanagi.layer.configure: (entryId: string, options: { [string]: any }) -> ()
```

Values that survive reloads and restarts.

#### `kusanagi.state.get`

```lua
kusanagi.state.get: (key: string) -> any
```

#### `kusanagi.state.set`

```lua
kusanagi.state.set: (key: string, value: any) -> ()
```

#### `kusanagi.state.watch`

```lua
kusanagi.state.watch: (key: string, callback: (value: any) -> ()) -> ()
```

#### `kusanagi.json`

```lua
kusanagi.json: { decode: (text: string) -> any, encode: (value: any) -> string }
```

#### `kusanagi.string`

```lua
kusanagi.string: { trim: (s: string) -> string, urlEncode: (s: string) -> string, urlDecode: (s: string) -> string }
```

#### `kusanagi.sound`

```lua
kusanagi.sound: { load: (name: string, path: string, callback: (ok: boolean) -> ()) -> (), play: (name: string) -> () }
```

#### `kusanagi.osd`

```lua
kusanagi.osd: { show: (glyph: string, text: string?, options: { progress: number?, inactive: boolean? }) -> () }
```

#### `kusanagi.idle.watch`

```lua
kusanagi.idle.watch: (timeoutMs: number, onIdle: () -> (), onResume: () -> (), options: { ignoreInhibitors: boolean? }?) -> number
```

#### `kusanagi.idle.unwatch`

```lua
kusanagi.idle.unwatch: (id: number) -> ()
```

#### `kusanagi.nightlight.state`

```lua
kusanagi.nightlight.state: () -> { [string]: any }
```

#### `kusanagi.nightlight.setEnabled`

```lua
kusanagi.nightlight.setEnabled: (enabled: boolean) -> ()
```

#### `kusanagi.nightlight.toggle`

```lua
kusanagi.nightlight.toggle: () -> ()
```

#### `kusanagi.nightlight.setForce`

```lua
kusanagi.nightlight.setForce: (force: boolean) -> ()
```

#### `kusanagi.nightlight.toggleForce`

```lua
kusanagi.nightlight.toggleForce: () -> ()
```

#### `kusanagi.nightlight.setTemperature`

```lua
kusanagi.nightlight.setTemperature: (kelvin: number) -> ()
```

#### `kusanagi.nightlight.watch`

```lua
kusanagi.nightlight.watch: (callback: (state: any) -> ()) -> number
```

#### `kusanagi.nightlight.unwatch`

```lua
kusanagi.nightlight.unwatch: (id: number) -> ()
```

#### `kusanagi.compositor.name`

```lua
kusanagi.compositor.name: () -> string
```

"mango", "niri", "hyprland", "sway", ...

#### `kusanagi.compositor.subscribe`

```lua
kusanagi.compositor.subscribe: (options: { [string]: any }?, callback: (event: string, data: any) -> ()) -> number?
```

#### `kusanagi.compositor.unsubscribe`

```lua
kusanagi.compositor.unsubscribe: (id: number) -> ()
```

## callbacks you can define

```
update()                         every setUpdateInterval ms (menus: every second after setWantsSecondTicks)
onClick() onRightClick() onMiddleClick()
onScroll(axis: "vertical" | "horizontal", steps: number, startsGesture: boolean)
onHover(hovered: boolean)
onOpen() onClose()               menus
onKey(key: string, pressed: boolean, isRepeat: boolean)   menus listing keys in capture_keys
onIpc(event: string, payload: string)   kusanagi msg plugin user/<name>:main <bar> <event> [payload]
onConfigChanged()                its options changed
onFrameTick(dtMs: number)        after setNeedsFrameTick(true)
onExit()                         before a reload or shutdown
```

