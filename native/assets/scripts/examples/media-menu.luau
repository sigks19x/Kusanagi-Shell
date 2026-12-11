--! menu
--! width = 380
--! height = "content"
--! max_height = 500
-- Media menu: cover, title, a progress bar and the controls. Opened by media.luau (right click).

local function fmt(ms)
  local s = math.floor((ms or 0) / 1000)
  return string.format("%d:%02d", s // 60, s % 60)
end

local function draw()
  local p = kusanagi.mediaPlayer()
  if p == nil or p.title == nil then
    panel.render(ui.column({ padding = 20 }, { ui.label({ text = "Nothing is playing", color = "on_surface_variant" }) }))
    return
  end
  local progress = (p.lengthMs and p.lengthMs > 0) and (p.positionMs or 0) / p.lengthMs or 0
  local cover = (p.artUrl and p.artUrl:sub(1, 7) == "file://") and p.artUrl:sub(8) or nil
  panel.render(ui.column({ gap = 14, padding = 18 }, {
    ui.row({ gap = 14, align = "center" }, {
      cover and ui.image({ path = cover, width = 72, height = 72, radius = 8, fit = "cover" })
            or ui.box({ width = 72, height = 72, radius = 8, fill = "surface_container" }),
      ui.column({ gap = 4, flexGrow = 1 }, {
        ui.label({ text = p.title, fontWeight = "bold", fontSize = 14, maxLines = 2 }),
        ui.label({ text = table.concat(p.artists or {}, ", "), color = "on_surface_variant", maxLines = 1 }),
        ui.label({ text = p.identity or "", color = "on_surface_variant", fontSize = 11 }),
      }),
    }),
    ui.progress({ progress = progress, height = 4 }),
    ui.row({ justify = "space_between" }, {
      ui.label({ text = fmt(p.positionMs), fontSize = 11, color = "on_surface_variant" }),
      ui.label({ text = fmt(p.lengthMs), fontSize = 11, color = "on_surface_variant" }),
    }),
    ui.row({ gap = 8, justify = "center" }, {
      ui.button({ glyph = "player-skip-back", variant = "ghost", onClick = function() kusanagi.msg("media", "previous") end }),
      ui.button({ glyph = p.status == "Playing" and "player-pause" or "player-play", variant = "primary",
                  onClick = function() kusanagi.msg("media", "toggle") end }),
      ui.button({ glyph = "player-skip-forward", variant = "ghost", onClick = function() kusanagi.msg("media", "next") end }),
    }),
  }))
end

function onOpen()
  panel.setWantsSecondTicks(true) -- update() every second while open
  draw()
end

function update() draw() end
