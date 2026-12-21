#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API OutlinedCardComponent {
  friend class Composer;
  OutlinedCardComponent() = default;

 protected:
  ~OutlinedCardComponent() = default;

 public:
  void OutlinedCard(const Modifier& modifier,
                    const std::function<void()>& body);
};

}  // namespace simpleutils::gui::compose
