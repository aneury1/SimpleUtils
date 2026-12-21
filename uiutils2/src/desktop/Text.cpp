#include <algorithm>
#include <uiutils/desktop/Desktop.hpp>
namespace simpleutils::gui::desktop {
std::size_t codePoints(std::string_view text) {
  return static_cast<std::size_t>(
      std::count_if(text.begin(), text.end(),
                    [](unsigned char c) { return (c & 0xc0) != 0x80; }));
}
}  // namespace simpleutils::gui::desktop
