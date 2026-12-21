#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Solar() {
  Theme t = Theme::custom("Solar", true);
  t.bodyBackground = "#292418";
  t.surface = "#38301f";
  t.surfaceAlt = "#473c27";
  t.bodyText = "#fff2d1";
  t.mutedText = "#d3c29d";
  t.border = "#64563b";
  t.inputBackground = "#2e291b";
  t.inputBorder = "#8b7953";
  t.focusRing = "#ffbd59";
  t.disabledBackground = "#4a4030";
  t.disabledBorder = "#64563b";
  t.disabledText = "#a79878";
  t.codeText = "#f7b97e";
  detail::applyShape(t, 10, 40, 10, 18);
  detail::applyAccents(t, {"#ffc15e", "#d0ae80", "#9bd086", "#ff9a81",
                           "#f9dc6e", "#97d8d9", "#ffe9bb", "#54472d"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
