#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void MenuBarComponent::MenuBar(const std::vector<MenuSpec>& menus) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::MenuBar;
  node.menus = menus;
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
