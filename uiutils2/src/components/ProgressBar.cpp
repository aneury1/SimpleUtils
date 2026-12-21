#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void ProgressBarComponent::ProgressBar(int value, int maximum, Variant variant,
                                       Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::ProgressBar;
  node.progress = value;
  node.progressMax = maximum;
  node.variant = variant;
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
