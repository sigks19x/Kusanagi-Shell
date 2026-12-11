--! widget
-- A bar widget. Put it in a bar with Settings → Scripts → "Add to bar", or by hand in settings.json:
--   "bars": [ { ..., "end": [ { "type": "script", "name": "NAME" } ] } ]
-- Save the file and it reloads by itself. Guide: kusanagi script docs

kusanagi.setUpdateInterval(1000) -- call update() once a second

function update()
  barWidget.setGlyph("sparkles")
  barWidget.setText(os.date("%H:%M"))
end

function onClick()
  -- open the menu made by `kusanagi script new NAME-menu --menu`
  kusanagi.togglePanel("user/NAME-menu:main")
end

function onRightClick()
  kusanagi.openSettings()
end
