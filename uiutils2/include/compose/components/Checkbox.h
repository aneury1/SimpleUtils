#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API CheckboxComponent {
  friend class Composer;
  CheckboxComponent() = default;

 protected:
  ~CheckboxComponent() = default;

 public:
  void Checkbox(const std::string& label, bool checked,
                std::function<void(bool)> onCheckedChange,
                Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
