#include <compose/Composer.h>
#include <algorithm>

namespace simpleutils::gui::compose {

void HeadingComponent::Heading(const std::string& text, int level,
                               Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  const int clamped = std::max(1, std::min(6, level));
  static constexpr TextStyle styles[] = {
      TextStyle::Heading1, TextStyle::Heading2, TextStyle::Heading3,
      TextStyle::Heading4, TextStyle::Heading5, TextStyle::Heading6};
  compose.Text(text, styles[static_cast<std::size_t>(clamped - 1)],
               std::move(modifier));
}

}  // namespace simpleutils::gui::compose
