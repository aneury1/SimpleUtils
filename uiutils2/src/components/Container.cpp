#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void ContainerComponent::Container(const Modifier& modifier,
                                   const std::function<void()>& body) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Container, modifier, body);
}

void ContainerComponent::Container(const std::function<void()>& body,
                                   Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Container, modifier, body);
}

}  // namespace simpleutils::gui::compose
