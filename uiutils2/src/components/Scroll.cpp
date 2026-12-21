#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void ScrollComponent::Scroll(const Modifier& modifier,
                             const std::function<void()>& body) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Scroll, modifier, body);
}

void ScrollComponent::Scroll(const std::function<void()>& body,
                             Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Scroll, modifier, body);
}

}  // namespace simpleutils::gui::compose
