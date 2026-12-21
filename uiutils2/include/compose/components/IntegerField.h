#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API IntegerFieldComponent {
  friend class Composer;
  IntegerFieldComponent() = default;

 protected:
  ~IntegerFieldComponent() = default;

 public:
  void IntegerField(int value, int minimum, int maximum,
                    std::function<void(int)> changed, Modifier modifier = {},
                    int step = 1);
};

}  // namespace simpleutils::gui::compose
