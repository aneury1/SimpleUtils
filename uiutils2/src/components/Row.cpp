#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void RowComponent::Row(const Modifier& modifier,
                       const std::function<void()>& body) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Row, modifier, body);
}

void RowComponent::Row(const std::function<void()>& body, Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Row, modifier, body);
}

}  // namespace simpleutils::gui::compose
