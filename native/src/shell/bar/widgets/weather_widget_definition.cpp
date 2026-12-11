#include "shell/bar/widgets/weather_widget_definition.h"

#include "shell/bar/glyph_value_definition.h"

const kusanagi::bar::WidgetDefinition<WeatherWidget::Options>& weatherWidgetDefinition() {
  using kusanagi::bar::field;
  using kusanagi::bar::glyphPositionField;
  using kusanagi::bar::peekDelayField;
  using kusanagi::bar::peekField;
  using Options = WeatherWidget::Options;

  settings::WidgetSettingVisibility textShown;
  textShown.any = {
      {.key = "show_condition", .values = {"true"}},
      {.key = "show_temperature", .values = {"true"}},
  };

  static const kusanagi::bar::WidgetDefinition<Options> definition{
      .type = "weather",
      .fields = {
          field<&Options::maxWidth>({
              .key = "max_length",
              .minValue = 40.0,
              .maxValue = 800.0,
              .step = 1.0,
          }),
          field<&Options::showCondition>({
              .key = "show_condition",
          }),
          field<&Options::showTemperature>({
              .key = "show_temperature",
          }),
          glyphPositionField<Options>(textShown),
          peekField<Options>(textShown),
          peekDelayField<Options>(textShown),
      },
  };
  return definition;
}
