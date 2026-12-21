#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void OutlineButtonComponent::OutlineButton(const std::string& label,
                                           std::function<void()> onClick,
                                           Modifier modifier, Variant variant,
                                           ButtonSize size) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Button;
  node.text = label;
  node.onClick = std::move(onClick);
  node.modifier = std::move(modifier);
  node.variant = variant;
  node.buttonSize = size;
  node.outline = true;
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
