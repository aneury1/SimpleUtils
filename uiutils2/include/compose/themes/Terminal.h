#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Terminal() {
  Theme t = Theme::custom("Terminal", true);
  t.bodyBackground = "#07140b";
  t.surface = "#0b1e11";
  t.surfaceAlt = "#102b19";
  t.bodyText = "#d1ffe0";
  t.mutedText = "#95c6a4";
  t.border = "#36583e";
  t.inputBackground = "#07140b";
  t.inputBorder = "#527d5c";
  t.focusRing = "#70ff98";
  t.disabledBackground = "#183222";
  t.disabledBorder = "#36583e";
  t.disabledText = "#6e9a7a";
  t.codeText = "#b8ffc4";
  detail::applyShape(t, 0, 34, 10, 12);
  t.fontFamily = "monospace";
  detail::applyAccents(t, {"#6ce991", "#9bcfa8", "#71f59d", "#ff7777",
                           "#e9db70", "#80dfd7", "#ddffe5", "#294a33"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
