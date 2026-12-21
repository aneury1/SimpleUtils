#pragma once
#include <compose/themes/Preset.h>

namespace simpleutils::gui::compose::themes {
inline Theme Forest() {
  Theme t = Theme::custom("Forest", false);
  t.bodyBackground = "#f3f6ed";
  t.surface = "#fffff7";
  t.surfaceAlt = "#e5eddf";
  t.bodyText = "#253d2b";
  t.mutedText = "#53694e";
  t.border = "#c8d8c0";
  t.inputBackground = "#fffff9";
  t.inputBorder = "#92ac87";
  t.focusRing = "#589a68";
  t.disabledBackground = "#e3e8db";
  t.disabledBorder = "#c8d8c0";
  t.disabledText = "#84947e";
  t.codeText = "#466b3e";
  detail::applyShape(t, 16, 42, 10, 20);
  detail::applyAccents(t, {"#407745", "#657b51", "#267d57", "#b1494b",
                           "#a46b13", "#307985", "#e8f0dd", "#253d2b"});
  return t;
}
}  // namespace simpleutils::gui::compose::themes
