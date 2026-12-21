#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Arctic() {
  Theme t = Theme::custom("Arctic", false);
  t.bodyBackground = "#f3f8fc";
  t.surface = "#ffffff";
  t.surfaceAlt = "#e8f1f8";
  t.bodyText = "#183246";
  t.mutedText = "#526a7d";
  t.border = "#c8dae8";
  t.inputBackground = "#ffffff";
  t.inputBorder = "#95b2c7";
  t.focusRing = "#4b9dcf";
  t.disabledBackground = "#e3ebf2";
  t.disabledBorder = "#c8dae8";
  t.disabledText = "#7c8f9e";
  t.codeText = "#24558c";
  detail::applyShape(t, 12, 40, 10, 20);
  detail::applyAccents(t, {"#2476a9", "#527c94", "#247c62", "#b6374a",
                           "#a86a11", "#087c99", "#e4f0f8", "#183246"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
