#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void OutlinedCardComponent::OutlinedCard(const Modifier& modifier,
                                         const std::function<void()>& body) {
  auto& compose = static_cast<Composer&>(*this);
  compose.Card(modifier, CardDefaults::outlined(), body);
}

}  // namespace simpleutils::gui::compose
