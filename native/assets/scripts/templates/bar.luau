--! bar
-- A whole bar drawn by this one script. Use it as a bar in settings.json:
--   "bars": [ { "position": "top", "size": 32, "script": "NAME" } ]
-- The bar keeps its surface (position, size, screen, background); everything on it is yours.
-- Save the file and it reloads by itself. Guide: kusanagi script docs

kusanagi.setUpdateInterval(1000)

local function chip(glyph, text, onClick)
  return ui.row({ gap = 6, align = "center", paddingH = 10, onClick = onClick }, {
    ui.glyph({ name = glyph, color = "primary" }),
    ui.label({ text = text }),
  })
end

function update()
  local stats = kusanagi.systemStats()
  barWidget.render(ui.row({ align = "center", paddingH = 8, width = barWidget.size() }, {
    chip("sparkles", "NAME", function() kusanagi.msg("panel-toggle", "launcher") end),
    ui.spacer({ flexGrow = 1 }),
    ui.label({ text = os.date("%a %d %b  %H:%M"), fontWeight = "bold" }),
    ui.spacer({ flexGrow = 1 }),
    chip("cpu", string.format("%d%%", stats.cpu.usagePercent or 0)),
    chip("power", "", function() kusanagi.msg("session", "lock") end),
  }))
end
