#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API TextAreaComponent {
  friend class Composer;
  TextAreaComponent() = default;

 protected:
  ~TextAreaComponent() = default;

 public:
  void TextArea(const std::string& value,
                std::function<void(const std::string&)> onValueChange,
                const std::string& placeholder = {}, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
