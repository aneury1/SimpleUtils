#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Midnight() {
  Theme t = Theme::custom("Midnight", true);
  t.bodyBackground = "#0d1222";
  t.surface = "#151d32";
  t.surfaceAlt = "#202b43";
  t.bodyText = "#e8eefc";
  t.mutedText = "#a4b3ce";
  t.border = "#364563";
  t.inputBackground = "#101729";
  t.inputBorder = "#516481";
  t.focusRing = "#93b5ff";
  t.disabledBackground = "#273149";
  t.disabledBorder = "#364563";
  t.disabledText = "#8796b3";
  t.codeText = "#c4b5fd";
  detail::applyShape(t, 12, 40, 10, 20);
  detail::applyAccents(t, {"#829fff", "#9ca9cc", "#6fd5a0", "#ff8396",
                           "#f7cf72", "#6ad0ec", "#e8eefc", "#34405b"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
