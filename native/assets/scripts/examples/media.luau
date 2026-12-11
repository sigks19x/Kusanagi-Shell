--! widget
-- Media: what's playing; click to play/pause, scroll to skip, right click for the media menu (media-menu.luau).

kusanagi.setUpdateInterval(1000)

function update()
  local p = kusanagi.mediaPlayer()
  if p == nil or p.title == nil or p.title == "" then
    barWidget.setVisible(false)
    return
  end
  barWidget.setVisible(true)
  barWidget.setGlyph(p.status == "Playing" and "player-pause" or "player-play")
  local artist = p.artists and p.artists[1]
  local text = artist and (artist .. " — " .. p.title) or p.title
  if #text > 40 then text = string.sub(text, 1, 39) .. "…" end
  barWidget.setText(text)
end

function onClick() kusanagi.msg("media", "toggle") end
function onRightClick() kusanagi.togglePanel("user/media-menu:main") end
function onScroll(axis, steps)
  if axis == "vertical" then kusanagi.msg("media", steps > 0 and "next" or "previous") end
end
