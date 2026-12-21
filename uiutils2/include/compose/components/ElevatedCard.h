#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API ElevatedCardComponent {
  friend class Composer;
  ElevatedCardComponent() = default;

 protected:
  ~ElevatedCardComponent() = default;

 public:
  void ElevatedCard(const Modifier& modifier,
                    const std::function<void()>& body);
};

}  // namespace simpleutils::gui::compose
