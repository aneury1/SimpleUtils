#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Sandstone() {
  Theme t = Theme::custom("Sandstone", false);
  t.bodyBackground = "#f8f2e8";
  t.surface = "#fffcf6";
  t.surfaceAlt = "#f1e7d8";
  t.bodyText = "#46372a";
  t.mutedText = "#746150";
  t.border = "#dbcbb7";
  t.inputBackground = "#fffdf9";
  t.inputBorder = "#b8a18a";
  t.focusRing = "#c38a4f";
  t.disabledBackground = "#ece0d1";
  t.disabledBorder = "#dbcbb7";
  t.disabledText = "#948372";
  t.codeText = "#a14b27";
  detail::applyShape(t, 8, 40, 11, 20);
  detail::applyAccents(t, {"#9b5735", "#856f56", "#537a48", "#b84640",
                           "#a26a1c", "#397b85", "#f4eadc", "#493629"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
