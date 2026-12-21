#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Monochrome() {
  Theme t = Theme::custom("Monochrome", false);
  t.bodyBackground = "#f5f5f5";
  t.surface = "#ffffff";
  t.surfaceAlt = "#eaeaea";
  t.bodyText = "#151515";
  t.mutedText = "#545454";
  t.border = "#c8c8c8";
  t.inputBackground = "#ffffff";
  t.inputBorder = "#999999";
  t.focusRing = "#535353";
  t.disabledBackground = "#e5e5e5";
  t.disabledBorder = "#c8c8c8";
  t.disabledText = "#808080";
  t.codeText = "#333333";
  detail::applyShape(t, 0, 38, 10, 16);
  detail::applyAccents(t, {"#282828", "#606060", "#586658", "#71545b",
                           "#786c4a", "#4f6571", "#e9e9e9", "#181818"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
