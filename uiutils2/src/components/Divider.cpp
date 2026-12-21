#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void DividerComponent::Divider(Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Divider;
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
