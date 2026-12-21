#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

enum class TextStyle {
  Body,
  Lead,
  Muted,
  Small,
  Heading1,
  Heading2,
  Heading3,
  Heading4,
  Heading5,
  Heading6,
  Code
};

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API TextComponent {
  friend class Composer;
  TextComponent() = default;

 protected:
  ~TextComponent() = default;

 public:
  void Text(const std::string& text, Modifier modifier = {});
  void Text(const std::string& text, TextStyle style, Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
