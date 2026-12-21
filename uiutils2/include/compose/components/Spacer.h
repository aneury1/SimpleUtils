#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API SpacerComponent {
  friend class Composer;
  SpacerComponent() = default;

 protected:
  ~SpacerComponent() = default;

 public:
  void Spacer(Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
