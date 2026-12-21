#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void ChoiceComponent::Choice(const std::vector<std::string>& options,
                             int selected,
                             std::function<void(int)> onSelectionChange,
                             Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Choice;
  node.options = options;
  node.selected = selected;
  node.onSelectionChange = std::move(onSelectionChange);
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
