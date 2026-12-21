#include <compose/Composer.h>
#include <compose/Drawing.hpp>

namespace simpleutils::gui::compose {

void CanvasComponent::Canvas(const DrawingSpec& spec, Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  if (!spec.viewport || !spec.draw)
    throw std::invalid_argument("Canvas requires viewport and draw callback");
  Node node;
  node.kind = NodeKind::Drawing;
  node.drawing = std::make_shared<DrawingSpec>(spec);
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
