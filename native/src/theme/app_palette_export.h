#pragma once

namespace kusanagi::theme {

  // Writes the palette the shell is showing to $XDG_CONFIG_HOME/tachikoma/colors.toml, the file the
  // Tachikoma file manager watches, so it follows every theme change without a template. Call it once
  // the palette has settled, not on every frame of a transition. Unchanged palettes are not rewritten.
  void exportPaletteToApps();

} // namespace kusanagi::theme
