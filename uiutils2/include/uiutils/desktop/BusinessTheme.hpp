#pragma once
#include <array>
#include <uiutils/desktop/Desktop.hpp>
namespace simpleutils::gui::desktop::business {
using Palette = std::array<const char*, 14>;
inline constexpr std::array<Palette, 7> palettes{
    {{{"#F3F5F9", "#FFFFFF", "#17233A", "#53637E", "#453FC1", "#EFEDFF",
       "#171D38", "#36386B", "#DBDEF3", "#99E4DA", "#E5F5F2", "#F6F7FC",
       "#FFFFFF", "#FFFFFF"}},
     {{"#101521", "#1B2333", "#F0F3FA", "#B5C2D8", "#5C55C8", "#29304B",
       "#121929", "#3C3B74", "#D6DEF0", "#8EE2D4", "#1A393D", "#222D42",
       "#FFFFFF", "#FFFFFF"}},
     {{"#000000", "#151515", "#FFFFFF", "#FFFFFF", "#FFDC40", "#232323",
       "#000000", "#FFDC40", "#FFFFFF", "#FFDC40", "#232323", "#222222",
       "#000000", "#FFFFFF"}},
     {{"#EBF4FB", "#FFFFFF", "#0D2947", "#496782", "#0068B9", "#DAEDFF",
       "#092D52", "#075DA4", "#DAEDFC", "#7EE8EA", "#DCF8F7", "#F2F9FD",
       "#FFFFFF", "#FFFFFF"}},
     {{"#EDF4ED", "#FFFFFF", "#132F29", "#47665B", "#09674F", "#D8F1E5",
       "#0B382F", "#106850", "#D4F1DF", "#A8E8B4", "#E6F5DF", "#F4F9F4",
       "#FFFFFF", "#FFFFFF"}},
     {{"#FAF1E6", "#FFFDFA", "#3B241E", "#76584B", "#A63F22", "#FBE3D5",
       "#47261F", "#98432A", "#FFE6D7", "#FFD59F", "#FFF0CB", "#FCF6EF",
       "#FFFFFF", "#FFFFFF"}},
     {{"#100F20", "#201F38", "#FAF8FF", "#C0BDD8", "#653FCA", "#39315B",
       "#17152D", "#5837B7", "#E7E1FC", "#C6B4FF", "#332D53", "#282641",
       "#FFFFFF", "#FFFFFF"}}}};
// All navigation layouts share the navy and violet palette from panel A.
inline constexpr Palette panelPalette{
    {"#F5F6FB", "#FFFFFF", "#19213B", "#616C80", "#5947D6", "#EFEDFF",
     "#191E39", "#5746CC", "#D4D9EB", "#99E4DA", "#E5F6F1", "#F7F8FC",
     "#FFFFFF", "#FFFFFF"}};
enum Role {
  Canvas,
  Surface,
  Ink,
  Muted,
  Accent,
  Soft,
  Sidebar,
  Active,
  SidebarText,
  Teal,
  TealSurface,
  Stripe,
  OnAccent,
  Title
};
inline const char* color(int theme, Role role) {
  return palettes.at(theme).at(role);
}
inline void apply(Widget& w, int theme, Role bg, Role fg, int size = 11,
                  bool bold = false) {
  w.applyStyle(Color(color(theme, bg)), Color(color(theme, fg)),
               Font(size).bold(bold));
}
inline void inputs(Widget& w, int theme) {
  for (auto* c : w.children()) {
    if (c->isInput())
      apply(*c, theme, Surface, Ink);
    inputs(*c, theme);
  }
}
}  // namespace simpleutils::gui::desktop::business
