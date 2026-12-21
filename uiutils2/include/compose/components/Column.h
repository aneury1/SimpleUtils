#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API ColumnComponent {
  friend class Composer;
  ColumnComponent() = default;

 protected:
  ~ColumnComponent() = default;

 public:
  void Column(const Modifier& modifier, const std::function<void()>& body);
  void Column(const std::function<void()>& body, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
