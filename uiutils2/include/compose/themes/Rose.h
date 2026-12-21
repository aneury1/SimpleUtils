#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Rose() {
  Theme t = Theme::custom("Rose", false);
  t.bodyBackground = "#fff3f6";
  t.surface = "#ffffff";
  t.surfaceAlt = "#ffe7ee";
  t.bodyText = "#4a2836";
  t.mutedText = "#795363";
  t.border = "#efc6d4";
  t.inputBackground = "#ffffff";
  t.inputBorder = "#c99aaa";
  t.focusRing = "#d85b87";
  t.disabledBackground = "#f5dce5";
  t.disabledBorder = "#efc6d4";
  t.disabledText = "#a37e8b";
  t.codeText = "#a64168";
  detail::applyShape(t, 20, 42, 10, 20);
  detail::applyAccents(t, {"#bc3567", "#93677e", "#357f65", "#b92e4a",
                           "#a96b13", "#357e9e", "#ffe4ed", "#4a2836"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
