#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void TabsComponent::Tabs(const std::vector<std::string>& labels, int selected,
                         std::function<void(int)> onSelectionChange,
                         Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Tabs;
  node.options = labels;
  node.selected = selected;
  node.onSelectionChange = std::move(onSelectionChange);
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
