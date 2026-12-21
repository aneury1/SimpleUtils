#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API ContainerComponent {
  friend class Composer;
  ContainerComponent() = default;

 protected:
  ~ContainerComponent() = default;

 public:
  void Container(const Modifier& modifier, const std::function<void()>& body);
  void Container(const std::function<void()>& body, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
