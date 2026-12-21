#pragma once
#include <compose/Export.hpp>
#include <string>
namespace simpleutils::gui::retained {
struct Size {
  int width = -1, height = -1;
};
enum class Role {
  Normal,
  Title,
  Subtitle,
  Heading,
  Muted,
  Primary,
  Sidebar,
  Brand,
  Accent,
  Surface,
  Canvas,
  Code
};
struct UIUTILS_API Theme {
  std::string name = "Panel A";
  std::string background = "#F3F4FA", surface = "#FFFFFF", text = "#19223B",
              muted = "#51607A";
  std::string primary = "#5741C8", onPrimary = "#FFFFFF", navy = "#181D38",
              onNavy = "#ECEBFF", soft = "#EBE9FF", accent = "#513ACA";
  std::string font;
  int points = 11;
  virtual void configure() {}
  virtual ~Theme() = default;
  static Theme ocean();
  static Theme midnight();
  static Theme forest();
  static Theme terracotta();
};
struct Style {
  Role role = Role::Normal;
  Size minimum;
  int grow = 0, padding = 0, gap = 8;
  std::string background, foreground;
};
}  // namespace simpleutils::gui::retained
