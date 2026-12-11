--! widget
-- CPU graph: the last minute of CPU use as a line, with the current value beside it.

kusanagi.setUpdateInterval(1000)

local history = {}
local samples = 40

function update()
  local cpu = kusanagi.systemStats().cpu
  local usage = cpu.usagePercent or 0
  table.insert(history, usage / 100)
  if #history > samples then table.remove(history, 1) end

  barWidget.render(ui.row({ gap = 6, align = "center", tooltip = string.format("CPU %d%%  ·  %s °C", usage, cpu.tempC or "?") }, {
    ui.glyph({ name = "cpu", color = usage > 80 and "error" or "primary" }),
    ui.graph({ values = history, width = 60, height = 16, color = "primary", fillOpacity = 0.25 }),
    ui.label({ text = string.format("%2d%%", usage) }),
  }))
end

function onClick()
  kusanagi.runAsync({ "sh", "-c", "exec ${TERMINAL:-foot} -e btop || exec ${TERMINAL:-foot} -e top" })
end
