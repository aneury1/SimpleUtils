#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API OutlineButtonComponent {
  friend class Composer;
  OutlineButtonComponent() = default;

 protected:
  ~OutlineButtonComponent() = default;

 public:
  void OutlineButton(const std::string& label, std::function<void()> onClick,
                     Modifier modifier = {}, Variant variant = Variant::Primary,
                     ButtonSize size = ButtonSize::Medium);
};

}  // namespace simpleutils::gui::compose
