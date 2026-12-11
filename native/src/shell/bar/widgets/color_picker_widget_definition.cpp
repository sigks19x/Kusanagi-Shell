#include "shell/bar/widgets/color_picker_widget_definition.h"

#include "shell/bar/glyph_button_definition.h"

const kusanagi::bar::WidgetDefinition<ColorPickerWidget::Options>& colorPickerWidgetDefinition() {
  using Options = ColorPickerWidget::Options;

  static const kusanagi::bar::WidgetDefinition<Options> definition{
      .type = "color_picker",
      .fields = kusanagi::bar::glyphButtonFields<Options>(),
      .glyph = [](const Options& options) { return options.glyph; },
  };
  return definition;
}
