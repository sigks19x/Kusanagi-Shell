--! menu
--! width = 300
--! height = "content"
--! max_height = 420
-- Power menu: lock, suspend, log out, restart, shut down. Bind it to a key:
--   kusanagi msg panel-toggle user/power-menu:main

local actions = {
  { "lock",     "Lock",      "lock" },
  { "moon",     "Suspend",   "suspend" },
  { "logout",   "Log out",   "logout" },
  { "refresh",  "Restart",   "reboot" },
  { "power",    "Shut down", "shutdown" },
}

local confirming = nil

local function draw()
  local rows = { ui.label({ text = "Power", fontWeight = "bold", fontSize = 15 }) }
  for _, a in actions do
    local glyph, label, action = a[1], a[2], a[3]
    local needsConfirm = action == "reboot" or action == "shutdown" or action == "logout"
    local armed = confirming == action
    table.insert(rows, ui.button({
      glyph = glyph,
      text = armed and ("Click again to " .. string.lower(label)) or label,
      variant = armed and "destructive" or "ghost",
      contentAlign = "start",
      onClick = function()
        if needsConfirm and not armed then
          confirming = action
          draw()
          return
        end
        panel.close()
        kusanagi.msg("session", action)
      end,
    }))
  end
  panel.render(ui.column({ gap = 6, padding = 14 }, rows))
end

function onOpen()
  confirming = nil
  draw()
end
