#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API ChoiceComponent {
  friend class Composer;
  ChoiceComponent() = default;

 protected:
  ~ChoiceComponent() = default;

 public:
  void Choice(const std::vector<std::string>& options, int selected,
              std::function<void(int)> onSelectionChange,
              Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
