#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void ElevatedCardComponent::ElevatedCard(const Modifier& modifier,
                                         const std::function<void()>& body) {
  auto& compose = static_cast<Composer&>(*this);
  compose.Card(modifier, CardDefaults::elevated(), body);
}

}  // namespace simpleutils::gui::compose
