#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API ScrollComponent {
  friend class Composer;
  ScrollComponent() = default;

 protected:
  ~ScrollComponent() = default;

 public:
  void Scroll(const Modifier& modifier, const std::function<void()>& body);
  void Scroll(const std::function<void()>& body, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
