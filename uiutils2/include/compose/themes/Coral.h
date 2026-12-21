#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Coral() {
  Theme t = Theme::custom("Coral", false);
  t.bodyBackground = "#fff6f1";
  t.surface = "#ffffff";
  t.surfaceAlt = "#ffe9de";
  t.bodyText = "#442d27";
  t.mutedText = "#785b51";
  t.border = "#edc8b7";
  t.inputBackground = "#ffffff";
  t.inputBorder = "#c79e8c";
  t.focusRing = "#f18663";
  t.disabledBackground = "#f5e2d9";
  t.disabledBorder = "#edc8b7";
  t.disabledText = "#a88e83";
  t.codeText = "#a94b34";
  detail::applyShape(t, 14, 40, 10, 18);
  detail::applyAccents(t, {"#c65239", "#9a6a55", "#387c54", "#b63845",
                           "#a96a12", "#377f99", "#ffeadd", "#442d27"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
