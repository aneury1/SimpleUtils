#include <compose/Composer.h>
#include <algorithm>

namespace simpleutils::gui::compose {

void IntegerFieldComponent::IntegerField(int value, int minimum, int maximum,
                                         std::function<void(int)> changed,
                                         Modifier modifier, int step) {
  auto& compose = static_cast<Composer&>(*this);
  if (minimum > maximum || step < 1)
    throw std::invalid_argument("Invalid integer field bounds");
  Node node;
  node.kind = NodeKind::IntegerField;
  node.minimum = minimum;
  node.maximum = maximum;
  node.step = step;
  node.selected = std::clamp(value, minimum, maximum);
  node.onSelectionChange = std::move(changed);
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
