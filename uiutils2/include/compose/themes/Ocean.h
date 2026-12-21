#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Ocean() {
  Theme t = Theme::custom("Ocean", true);
  t.bodyBackground = "#072531";
  t.surface = "#0e3441";
  t.surfaceAlt = "#174753";
  t.bodyText = "#e7f8fb";
  t.mutedText = "#a4cbd2";
  t.border = "#32606e";
  t.inputBackground = "#0b2b37";
  t.inputBorder = "#507c88";
  t.focusRing = "#64d8ed";
  t.disabledBackground = "#254b57";
  t.disabledBorder = "#32606e";
  t.disabledText = "#89aeba";
  t.codeText = "#89e8da";
  detail::applyShape(t, 10, 40, 10, 20);
  detail::applyAccents(t, {"#54cddd", "#8fbac6", "#60d6ab", "#ff9394",
                           "#f7ce75", "#70b9fa", "#dff5f8", "#28525f"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
