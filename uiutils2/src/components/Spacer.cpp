#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void SpacerComponent::Spacer(Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Spacer;
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
