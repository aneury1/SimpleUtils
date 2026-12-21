#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API DividerComponent {
  friend class Composer;
  DividerComponent() = default;

 protected:
  ~DividerComponent() = default;

 public:
  void Divider(Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
