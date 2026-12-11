-- Kusanagi scripting API 1.0 — the stable contract: everything here keeps working in every 1.x release.
-- Type definitions for luau-lsp (autocomplete, hover docs and type checking).
-- `kusanagi script editor` sets your editor up to use this file. Full guide: kusanagi script docs

-- ─────────────────────────────────────────────── colours
-- A colour is a palette role ("primary", "on_surface", "surface_container", "error", ...), optionally with
-- an alpha ("primary/0.5"), or a hex string ("#e8505b", "#e8505b80").
export type Color = string

-- ─────────────────────────────────────────────── UI tree
export type Node = { type: string, props: { [string]: any }, children: { Node } }

export type Common = {
	width: number?, height: number?, flexGrow: number?, opacity: number?, visible: boolean?,
	key: string?, -- stable identity for a child in a list
}
export type Pointer = {
	onClick: (() -> ())?, onHover: ((hovered: boolean) -> ())?, tooltip: string?,
}
export type Layout = Common & Pointer & {
	gap: number?, padding: number?, paddingH: number?, paddingV: number?,
	align: ("start" | "center" | "end" | "stretch")?,
	justify: ("start" | "center" | "end" | "space_between")?,
	fill: Color?, radius: number?, border: Color?, borderWidth: number?,
	minWidth: number?, minHeight: number?, clip: boolean?,
}
export type LabelProps = Common & {
	text: string, fontSize: number?, color: Color?, fontWeight: ("normal" | "medium" | "bold" | number)?,
	maxWidth: number?, maxLines: number?, textAlign: ("start" | "center" | "end")?, fontFamily: string?,
	shadow: boolean?,
}
export type GlyphProps = Common & { name: string, size: number?, color: Color? }
export type ImageProps = Common & Pointer & {
	path: string, radius: number?, fit: ("contain" | "cover" | "fill")?, border: Color?, borderWidth: number?,
}
export type ButtonProps = Common & {
	text: string?, glyph: string?, fontSize: number?, glyphSize: number?,
	variant: ("default" | "primary" | "secondary" | "destructive" | "outline" | "ghost")?,
	contentAlign: ("start" | "center" | "end")?, enabled: boolean?, selected: boolean?,
	onClick: (() -> ())?, onRightClick: (() -> ())?, onHover: ((hovered: boolean) -> ())?,
	tooltip: string?, controlSize: ("small" | "medium" | "large")?,
}
export type SliderProps = Common & {
	min: number?, max: number?, step: number?, value: number, enabled: boolean?,
	onChange: ((value: number) -> ())?, onDragEnd: ((value: number) -> ())?,
}
export type ToggleProps = Common & { checked: boolean, enabled: boolean?, onChange: ((checked: boolean) -> ())? }
export type InputProps = Common & {
	value: string?, placeholder: string?, fontSize: number?, enabled: boolean?, password: boolean?,
	multiline: boolean?, focus: boolean?, submitOnEnter: boolean?, frameVisible: boolean?,
	onChange: ((text: string) -> ())?, onSubmit: ((text: string) -> ())?,
}
export type SelectProps = Common & {
	options: { string }, selectedIndex: number?, enabled: boolean?, placeholder: string?,
	onChange: ((index: number) -> ())?,
}
export type SegmentedProps = Common & { options: { string }, selectedIndex: number?, enabled: boolean?, onChange: ((index: number) -> ())? }
export type GraphProps = Common & {
	values: { number }, -- 0..1
	values2: { number }?, color: Color?, color2: Color?, lineWidth: number?, fillOpacity: number?,
}
export type ProgressProps = Common & { progress: number, fill: Color?, track: Color?, radius: number? }
export type RingProps = Common & { progress: number, fill: Color?, track: Color?, thickness: number? }
export type SeparatorProps = Common & { thickness: number?, color: Color?, spacing: number?, orientation: ("horizontal" | "vertical")? }
export type ScrollProps = Layout & { stickToBottom: boolean?, onScroll: ((offset: number) -> ())? }

declare ui: {
	column: (props: Layout?, children: { Node }?) -> Node,
	row: (props: Layout?, children: { Node }?) -> Node,
	box: (props: (Common & Pointer & { fill: Color?, radius: number?, border: Color?, borderWidth: number?, softness: number? })?) -> Node,
	label: (props: LabelProps) -> Node,
	glyph: (props: GlyphProps) -> Node,
	image: (props: ImageProps) -> Node,
	button: (props: ButtonProps) -> Node,
	slider: (props: SliderProps) -> Node,
	toggle: (props: ToggleProps) -> Node,
	input: (props: InputProps) -> Node,
	select: (props: SelectProps) -> Node,
	segmented: (props: SegmentedProps) -> Node,
	graph: (props: GraphProps) -> Node,
	progress: (props: ProgressProps) -> Node,
	ring: (props: RingProps) -> Node,
	separator: (props: SeparatorProps?) -> Node,
	spacer: (props: Common?) -> Node,
	scroll: (props: ScrollProps?, children: { Node }?) -> Node,
	markdown: (props: Common & { text: string }) -> Node,
	fillLabel: (props: LabelProps & { fillColor: Color?, fillProgress: number? }) -> Node,
	colorPicker: (props: Common & { value: string?, alpha: boolean?, onChange: ((hex: string) -> ())? }) -> Node,
	dragSource: (props: Layout & { dragType: string, payload: string, enabled: boolean? }, children: { Node }?) -> Node,
	dropZone: (props: Layout & { accepts: { string }, onDrop: ((payload: string) -> ())? }, children: { Node }?) -> Node,
}

-- ─────────────────────────────────────────────── a bar widget (`--! widget`)
declare barWidget: {
	--- Text mode: the label next to the glyph.
	setText: (text: string) -> (),
	--- Text mode: a Tabler icon name ("cpu", "clock", "player-play", ...).
	setGlyph: (name: string) -> (),
	setImage: (path: string) -> (),
	setTooltip: (text: string) -> (),
	clearTooltip: () -> (),
	setFont: (family: string) -> (),
	setColor: (color: Color) -> (),
	setGlyphColor: (color: Color) -> (),
	setVisible: (visible: boolean) -> (),
	--- Draw anything instead of glyph + text.
	render: (tree: Node) -> (),
	isVertical: () -> boolean,
	--- Width and height in logical pixels.
	size: () -> (number, number),
	outputName: () -> string?,
}

-- ─────────────────────────────────────────────── a menu (`--! menu`)
declare panel: {
	render: (tree: Node) -> (),
	close: () -> (),
	openContextMenu: (items: { { label: string, action: string } }) -> (),
	--- Call update() every second while the menu is open.
	setWantsSecondTicks: (wants: boolean) -> (),
	--- Call onFrameTick() every frame while open (animations).
	setNeedsFrameTick: (needs: boolean) -> (),
}

declare desktopWidget: {
	render: (tree: Node) -> (),
	setWantsSecondTicks: (wants: boolean) -> (),
	setNeedsFrameTick: (needs: boolean) -> (),
	setVisible: (visible: boolean) -> (),
}

-- ─────────────────────────────────────────────── data shapes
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
export type Player = {
	busName: string, identity: string?, desktopEntry: string?,
	status: "Playing" | "Paused" | "Stopped",
	trackId: string?, title: string?, artists: { string }?, album: string?, url: string?, artUrl: string?,
	positionMs: number?, lengthMs: number?, rate: number?,
}
export type ProcessResult = {
	exitCode: number, stdout: string, stderr: string, timedOut: boolean,
	stdoutTruncated: boolean, stderrTruncated: boolean,
}
export type HttpResult = { ok: boolean, status: number, body: string }

-- ─────────────────────────────────────────────── kusanagi.*
declare kusanagi: {
	--- "1.0". Scripts written for 1.0 keep working in every 1.x: later versions only add.
	apiVersion: string,
	--- How often update() runs, in milliseconds.
	setUpdateInterval: (ms: number) -> (),
	--- The keys set on this script where it is used (e.g. its bar entry), as a table.
	options: () -> { [string]: any },
	--- Run anything `kusanagi msg` can: kusanagi.msg("session", "lock"), kusanagi.msg("media", "toggle").
	msg: (...string) -> (),
	togglePanel: (panelId: string) -> (),
	openSettings: () -> (),
	log: (message: string) -> (),
	notify: (title: string, body: string?) -> (),
	notifyError: (title: string, body: string?) -> (),

	--- Run a command. A string runs through /bin/sh; a table is argv. Without a callback it is fire-and-forget.
	runAsync: (command: string | { string }, callback: ((result: ProcessResult) -> ())?, timeoutMs: number?) -> boolean,
	--- Stream a long-running command's output line by line.
	runStream: (command: string | { string }, onLine: (line: string) -> (), timeoutMs: number?) -> any,
	runInTerminal: (command: string) -> (),
	commandExists: (name: string) -> boolean,

	systemStats: () -> Stats,
	cpuCores: () -> { any },
	diskMounts: () -> { any },
	diskStats: (mount: string) -> any,
	setGpuMonitoring: (enabled: boolean) -> (),
	mediaPlayer: () -> Player?,
	outputs: () -> { { name: string, description: string, x: number, y: number, width: number, height: number, pixelWidth: number, pixelHeight: number, scale: number, focused: boolean } },
	focusedOutputName: () -> string?,
	nowMs: () -> number,

	getColor: (role: string) -> string?,
	isDarkMode: () -> boolean,
	wallpaperPath: (output: string) -> string?,
	setWallpaper: (output: string, path: string) -> (),
	wallpaperDirectory: () -> string,
	appIconPath: (appId: string, size: number?) -> string?,

	http: (request: { url: string, method: string?, body: string?, headers: { [string]: string }? }, callback: (result: HttpResult) -> ()) -> boolean,
	httpStream: (request: { url: string, method: string?, body: string?, headers: { [string]: string }? }, onChunk: (chunk: string) -> (), onDone: (result: HttpResult) -> ()) -> { stop: () -> () },
	download: (url: string, path: string, callback: (ok: boolean) -> ()) -> boolean,

	readFile: (path: string) -> string?,
	readFileAsync: (path: string, callback: (text: string?) -> ()) -> (),
	writeFile: (path: string, text: string) -> boolean,
	fileExists: (path: string) -> boolean,
	fileInfo: (path: string) -> { size: number, mtime: number, isDir: boolean }?,
	listDir: (path: string) -> { string },
	mkdirAll: (path: string) -> boolean,
	removeFile: (path: string) -> boolean,
	renameFile: (from: string, to: string) -> boolean,
	expandPath: (path: string) -> string,
	pluginDir: () -> string,
	pluginDataDir: () -> string,
	openPath: (path: string) -> (),
	revealPath: (path: string) -> (),
	getenv: (name: string) -> string?,

	copyToClipboard: (mime: string, data: string) -> (),
	clipboardText: () -> string?,
	calendarEvents: () -> { any },
	formatTime: (format: string, epochSeconds: number, timezone: string) -> string,
	timeFormat: () -> string,
	dateFormat: () -> string,
	fuzzyScore: (query: string, text: string) -> number,
	getConfig: (key: string) -> any,
	getSetting: (path: string) -> any,
	--- Translate a key from the plugin's translations (multi-file plugins); trp picks a plural form.
	tr: (key: string, vars: { [string]: any }?) -> string,
	trp: (key: string, count: number, vars: { [string]: any }?) -> string,
	isValidTimezone: (timezone: string) -> boolean,
	--- Load a font file so labels can use its family.
	loadFont: (path: string) -> string?,
	openColorPicker: (initialHex: string, callback: (hex: string?) -> ()) -> (),
	processMatches: (predicate: (process: { [string]: any }) -> boolean) -> boolean,
	flatpakAppInstalled: (appId: string) -> boolean,
	portalAvailable: () -> boolean,
	setWallpaperEnabled: (output: string, enabled: boolean) -> (),
	setWallpaperMask: (output: string, mask: { [string]: any }?) -> (),
	--- Layers (`--! layer`): full-screen or edge surfaces drawn by the script.
	layer: {
		show: (entryId: string?) -> (),
		hide: (entryId: string?) -> (),
		configure: (entryId: string, options: { [string]: any }) -> (),
	},

	--- Values that survive reloads and restarts.
	state: {
		get: (key: string) -> any,
		set: (key: string, value: any) -> (),
		watch: (key: string, callback: (value: any) -> ()) -> (),
	},
	json: { decode: (text: string) -> any, encode: (value: any) -> string },
	string: { trim: (s: string) -> string, urlEncode: (s: string) -> string, urlDecode: (s: string) -> string },
	sound: { load: (name: string, path: string, callback: (ok: boolean) -> ()) -> (), play: (name: string) -> () },
	osd: { show: (glyph: string, text: string?, options: { progress: number?, inactive: boolean? }) -> () },
	idle: {
		watch: (timeoutMs: number, onIdle: () -> (), onResume: () -> (), options: { ignoreInhibitors: boolean? }?) -> number,
		unwatch: (id: number) -> (),
	},
	nightlight: {
		state: () -> { [string]: any },
		setEnabled: (enabled: boolean) -> (),
		toggle: () -> (),
		setForce: (force: boolean) -> (),
		toggleForce: () -> (),
		setTemperature: (kelvin: number) -> (),
		watch: (callback: (state: any) -> ()) -> number,
		unwatch: (id: number) -> (),
	},
	compositor: {
		--- "mango", "niri", "hyprland", "sway", ...
		name: () -> string,
		subscribe: (options: { [string]: any }?, callback: (event: string, data: any) -> ()) -> number?,
		unsubscribe: (id: number) -> (),
	},
}

-- ─────────────────────────────────────────────── callbacks you can define
-- update()                         every setUpdateInterval ms (menus: every second after setWantsSecondTicks)
-- onClick() onRightClick() onMiddleClick()
-- onScroll(axis: "vertical" | "horizontal", steps: number, startsGesture: boolean)
-- onHover(hovered: boolean)
-- onOpen() onClose()               menus
-- onKey(key: string, pressed: boolean, isRepeat: boolean)   menus listing keys in capture_keys
-- onIpc(event: string, payload: string)   kusanagi msg plugin user/<name>:main <bar> <event> [payload]
-- onConfigChanged()                its options changed
-- onFrameTick(dtMs: number)        after setNeedsFrameTick(true)
-- onExit()                         before a reload or shutdown
