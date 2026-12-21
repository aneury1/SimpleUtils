#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API TabsComponent {
  friend class Composer;
  TabsComponent() = default;

 protected:
  ~TabsComponent() = default;

 public:
  void Tabs(const std::vector<std::string>& labels, int selected,
            std::function<void(int)> onSelectionChange, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
