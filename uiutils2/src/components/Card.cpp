#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void CardComponent::Card(const Modifier& modifier,
                         const std::function<void()>& body) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Card, modifier, body);
}

void CardComponent::Card(const std::function<void()>& body, Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Card, modifier, body);
}

void CardComponent::Card(const Modifier& modifier, CardOptions options,
                         const std::function<void()>& body) {
  Card(modifier, std::move(options), {}, body);
}

void CardComponent::Card(const Modifier& modifier, CardOptions options,
                         std::function<void()> onClick,
                         const std::function<void()>& body) {
  auto& compose = static_cast<Composer&>(*this);
  compose.pushContainer(NodeKind::Card, modifier, body);
  Node& card = compose.stack_.back()->children.back();
  card.cardOptions = std::move(options);
  card.onClick = std::move(onClick);
}

}  // namespace simpleutils::gui::compose
