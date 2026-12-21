#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Nordic() {
  Theme t = Theme::custom("Nordic", false);
  t.bodyBackground = "#eceff4";
  t.surface = "#ffffff";
  t.surfaceAlt = "#e5e9f0";
  t.bodyText = "#2e3440";
  t.mutedText = "#536276";
  t.border = "#c8d0dd";
  t.inputBackground = "#ffffff";
  t.inputBorder = "#9aa8bb";
  t.focusRing = "#5e81ac";
  t.disabledBackground = "#e1e5ec";
  t.disabledBorder = "#c8d0dd";
  t.disabledText = "#7b8797";
  t.codeText = "#5d4d85";
  detail::applyShape(t, 6, 36, 10, 16);
  detail::applyAccents(t, {"#41638e", "#697b94", "#387752", "#b84559",
                           "#a66b18", "#33768b", "#e5e9f0", "#2e3440"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
