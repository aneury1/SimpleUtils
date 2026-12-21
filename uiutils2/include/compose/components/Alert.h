#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API AlertComponent {
  friend class Composer;
  AlertComponent() = default;

 protected:
  ~AlertComponent() = default;

 public:
  void Alert(const std::string& text, Variant variant = Variant::Info,
             Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
