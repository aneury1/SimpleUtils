#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void ColumnComponent::Column(const Modifier& modifier,
                             const std::function<void()>& body) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Column, modifier, body);
}

void ColumnComponent::Column(const std::function<void()>& body,
                             Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Column, modifier, body);
}

}  // namespace simpleutils::gui::compose
