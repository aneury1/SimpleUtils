#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void AlertComponent::Alert(const std::string& text, Variant variant,
                           Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Alert;
  node.text = text;
  node.variant = variant;
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
