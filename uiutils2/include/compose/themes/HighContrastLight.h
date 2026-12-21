#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme HighContrastLight() {
  Theme t = Theme::custom("High Contrast Light", false);
  t.bodyBackground = "#ffffff";
  t.surface = "#ffffff";
  t.surfaceAlt = "#e8e8e8";
  t.bodyText = "#000000";
  t.mutedText = "#333333";
  t.border = "#000000";
  t.inputBackground = "#ffffff";
  t.inputBorder = "#000000";
  t.focusRing = "#0047ff";
  t.disabledBackground = "#e1e1e1";
  t.disabledBorder = "#000000";
  t.disabledText = "#555555";
  t.codeText = "#6900ab";
  detail::applyShape(t, 2, 44, 12, 20);
  t.progressHeight = 18;
  t.cardBorderWidth = 2;
  detail::applyAccents(t, {"#0037c9", "#353535", "#005d27", "#a60019",
                           "#815000", "#005e83", "#f0f0f0", "#000000"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
