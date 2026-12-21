#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Slate() {
  Theme t = Theme::custom("Slate", false);
  t.bodyBackground = "#edf1f5";
  t.surface = "#ffffff";
  t.surfaceAlt = "#e3e9ef";
  t.bodyText = "#243142";
  t.mutedText = "#526477";
  t.border = "#c8d3df";
  t.inputBackground = "#ffffff";
  t.inputBorder = "#95a7b8";
  t.focusRing = "#6181a6";
  t.disabledBackground = "#e0e7ef";
  t.disabledBorder = "#c8d3df";
  t.disabledText = "#8192a3";
  t.codeText = "#5a4f9d";
  detail::applyShape(t, 4, 34, 10, 14);
  detail::applyAccents(t, {"#395a83", "#64768b", "#287a5c", "#b44756",
                           "#a36c16", "#307c91", "#e3e9ef", "#243142"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
