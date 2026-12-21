#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void CheckboxComponent::Checkbox(const std::string& label, bool checked,
                                 std::function<void(bool)> onCheckedChange,
                                 Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Checkbox;
  node.text = label;
  node.checked = checked;
  node.onCheckedChange = std::move(onCheckedChange);
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
