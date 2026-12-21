#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API BadgeComponent {
  friend class Composer;
  BadgeComponent() = default;

 protected:
  ~BadgeComponent() = default;

 public:
  void Badge(const std::string& text, Variant variant = Variant::Secondary,
             Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
