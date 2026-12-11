--! menu
--! width = 340
--! height = "content"
--! max_height = 600
-- A menu (panel). Open it from a widget with kusanagi.togglePanel("user/NAME:main"),
-- from a key binding with:  kusanagi msg panel-toggle user/NAME:main
-- Save the file and it reloads by itself. Guide: kusanagi script docs

local clicks = 0

local function draw()
  panel.render(ui.column({ gap = 12, padding = 16 }, {
    ui.label({ text = "NAME", fontSize = 15, fontWeight = "bold" }),
    ui.label({ text = "Edit ~/.config/kusanagi/modules/NAME.luau", color = "on_surface_variant" }),
    ui.button({
      text = "Clicked " .. clicks .. " times",
      variant = "primary",
      onClick = function()
        clicks += 1
        draw()
      end,
    }),
    ui.button({ text = "Close", onClick = function() panel.close() end }),
  }))
end

function onOpen()
  draw()
end
