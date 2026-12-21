#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API ProgressBarComponent {
  friend class Composer;
  ProgressBarComponent() = default;

 protected:
  ~ProgressBarComponent() = default;

 public:
  void ProgressBar(int value, int maximum = 100,
                   Variant variant = Variant::Primary, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
