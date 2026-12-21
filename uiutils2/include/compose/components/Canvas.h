#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

struct DrawingSpec;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API CanvasComponent {
  friend class Composer;
  CanvasComponent() = default;

 protected:
  ~CanvasComponent() = default;

 public:
  void Canvas(const DrawingSpec& spec, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
