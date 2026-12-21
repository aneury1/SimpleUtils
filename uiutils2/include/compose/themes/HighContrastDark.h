#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme HighContrastDark() {
  Theme t = Theme::custom("High Contrast Dark", true);
  t.bodyBackground = "#000000";
  t.surface = "#101010";
  t.surfaceAlt = "#242424";
  t.bodyText = "#ffffff";
  t.mutedText = "#e0e0e0";
  t.border = "#ffffff";
  t.inputBackground = "#000000";
  t.inputBorder = "#ffffff";
  t.focusRing = "#ffff00";
  t.disabledBackground = "#303030";
  t.disabledBorder = "#bfbfbf";
  t.disabledText = "#b5b5b5";
  t.codeText = "#ff91ff";
  detail::applyShape(t, 2, 44, 12, 20);
  t.progressHeight = 18;
  t.cardBorderWidth = 2;
  detail::applyAccents(t, {"#8dc6ff", "#cccccc", "#8aff9f", "#ff9393",
                           "#ffff00", "#73f4ff", "#ffffff", "#4d4d4d"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
