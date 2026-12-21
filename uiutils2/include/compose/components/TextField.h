#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API TextFieldComponent {
  friend class Composer;
  TextFieldComponent() = default;

 protected:
  ~TextFieldComponent() = default;

 public:
  void TextField(const std::string& value,
                 std::function<void(const std::string&)> onValueChange,
                 const std::string& placeholder = {}, Modifier modifier = {},
                 bool password = false);
};

}  // namespace simpleutils::gui::compose
