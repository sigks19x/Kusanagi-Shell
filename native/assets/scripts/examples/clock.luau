--! widget
-- Clock: the time in the bar, the date in its tooltip. Scroll to switch 12/24 hour.

kusanagi.setUpdateInterval(1000)

local twelveHour = kusanagi.state.get("twelveHour") == true

function update()
  barWidget.setGlyph("clock")
  barWidget.setText(os.date(twelveHour and "%I:%M %p" or "%H:%M"))
  barWidget.setTooltip(os.date("%A, %d %B %Y"))
end

function onScroll()
  twelveHour = not twelveHour
  kusanagi.state.set("twelveHour", twelveHour)
  update()
end
