#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Graphite() {
  Theme t = Theme::custom("Graphite", true);
  t.bodyBackground = "#171717";
  t.surface = "#222222";
  t.surfaceAlt = "#303030";
  t.bodyText = "#f2f2f2";
  t.mutedText = "#b5b5b5";
  t.border = "#454545";
  t.inputBackground = "#1c1c1c";
  t.inputBorder = "#666666";
  t.focusRing = "#d0d0d0";
  t.disabledBackground = "#383838";
  t.disabledBorder = "#4a4a4a";
  t.disabledText = "#8f8f8f";
  t.codeText = "#e8b8d7";
  detail::applyShape(t, 4, 36, 10, 14);
  detail::applyAccents(t, {"#c7c7c7", "#929292", "#80c6a0", "#ff9292",
                           "#e7c36e", "#92bdd6", "#f1f1f1", "#454545"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
