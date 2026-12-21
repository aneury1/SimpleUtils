#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API HeadingComponent {
  friend class Composer;
  HeadingComponent() = default;

 protected:
  ~HeadingComponent() = default;

 public:
  void Heading(const std::string& text, int level = 1, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
