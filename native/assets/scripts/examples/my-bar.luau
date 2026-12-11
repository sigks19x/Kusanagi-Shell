--! bar
-- A complete bar in one script: workspaces button, clock in the middle, CPU, RAM, media and power.
-- Use it as a bar in settings.json:   "bars": [ { "position": "top", "size": 34, "script": "my-bar" } ]

kusanagi.setUpdateInterval(1000)

local function pill(children, onClick, tooltip)
  return ui.row({ gap = 6, align = "center", paddingH = 10, paddingV = 4, radius = 8,
                  fill = "surface_container/0.6", onClick = onClick, tooltip = tooltip }, children)
end

local function stat(glyph, value, warn)
  return { ui.glyph({ name = glyph, color = warn and "error" or "primary" }), ui.label({ text = value }) }
end

function update()
  local s = kusanagi.systemStats()
  local cpu = s.cpu.usagePercent or 0
  local ram = (s.ram.totalMb or 0) > 0 and math.floor(s.ram.usedMb / s.ram.totalMb * 100) or 0
  local media = kusanagi.mediaPlayer()
  local width = barWidget.size()

  local left = {
    pill({ ui.glyph({ name = "sparkles", color = "primary" }) }, function() kusanagi.msg("panel-toggle", "launcher") end, "Apps"),
  }
  if media and media.title and media.title ~= "" then
    table.insert(left, pill({
      ui.glyph({ name = media.status == "Playing" and "player-pause" or "player-play" }),
      ui.label({ text = media.title, maxWidth = 220 }),
    }, function() kusanagi.msg("media", "toggle") end))
  end

  barWidget.render(ui.row({ align = "center", gap = 8, paddingH = 8, width = width }, {
    ui.row({ gap = 8, align = "center", flexGrow = 1 }, left),
    ui.label({ text = os.date("%a %d %b   %H:%M"), fontWeight = "bold" }),
    ui.row({ gap = 8, align = "center", flexGrow = 1, justify = "end" }, {
      pill(stat("cpu", string.format("%d%%", cpu), cpu > 85)),
      pill(stat("device-desktop", string.format("%d%%", ram), ram > 90)),
      pill({ ui.glyph({ name = "power" }) }, function() kusanagi.togglePanel("user/power-menu:main") end, "Power"),
    }),
  }))
end
