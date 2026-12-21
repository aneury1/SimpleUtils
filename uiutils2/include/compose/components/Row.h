#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API RowComponent {
  friend class Composer;
  RowComponent() = default;

 protected:
  ~RowComponent() = default;

 public:
  void Row(const Modifier& modifier, const std::function<void()>& body);
  void Row(const std::function<void()>& body, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
