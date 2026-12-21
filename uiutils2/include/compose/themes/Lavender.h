#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Lavender() {
  Theme t = Theme::custom("Lavender", false);
  t.bodyBackground = "#f6f2ff";
  t.surface = "#ffffff";
  t.surfaceAlt = "#ebe2fa";
  t.bodyText = "#34294c";
  t.mutedText = "#685c80";
  t.border = "#d8cbea";
  t.inputBackground = "#ffffff";
  t.inputBorder = "#b1a1d1";
  t.focusRing = "#8f6dd3";
  t.disabledBackground = "#ebe3f5";
  t.disabledBorder = "#d8cbea";
  t.disabledText = "#9183a6";
  t.codeText = "#7146ad";
  detail::applyShape(t, 16, 42, 10, 20);
  detail::applyAccents(t, {"#7852b9", "#827099", "#36815e", "#be4260",
                           "#a87118", "#4078bc", "#ede6fa", "#34294c"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
