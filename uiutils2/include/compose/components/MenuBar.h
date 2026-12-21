#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// A native menu entry rendered in the window menu bar or a submenu.
struct MenuItem {
  std::string label;
  std::function<void()> onSelect;
  bool enabled = true;
  bool separator = false;
  bool checked = false;
  int commandId = 0;
  std::vector<MenuItem> children;
};

struct MenuSpec {
  std::string title;
  std::vector<MenuItem> items;
};

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API MenuBarComponent {
  friend class Composer;
  MenuBarComponent() = default;

 protected:
  ~MenuBarComponent() = default;

 public:
  void MenuBar(const std::vector<MenuSpec>& menus);
};

}  // namespace simpleutils::gui::compose
