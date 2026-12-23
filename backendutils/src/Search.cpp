#include "simpleutils/Search.h"

#include <sstream>
namespace simpleutils {
std::string searchKey(std::string_view text) {
  // Index by the second byte of UTF-8 Latin-1 letters from À through ÿ.
  constexpr std::string_view latin =
      "aaaaaa c"
      "eeeeiiii"
      "dnooooo "
      "ouuuuy  "
      "aaaaaa c"
      "eeeeiiii"
      "dnooooo "
      "ouuuuy y";
  static_assert(latin.size() == 64);
  std::string out;
  out.reserve(text.size());
  for (size_t i = 0; i < text.size(); ++i) {
    auto c = static_cast<unsigned char>(text[i]);
    if (i + 1 < text.size()) {
      auto next = static_cast<unsigned char>(text[i + 1]);
      if (c == 0xc3 && next >= 128 && next < 192 && latin[next - 128] != ' ') {
        out += latin[next - 128];
        ++i;
        continue;
      }
      if (c == 0xcc && (next == 128 || next == 129 || next == 130 || next == 131 || next == 136 ||
                        next == 167)) {
        ++i;
        continue;
      }
    }
    out += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
  }
  return out;
}
SearchQuery::SearchQuery(std::string_view text) {
  std::istringstream input(searchKey(text));
  for (std::string word; input >> word;) terms_.push_back(word);
}
bool SearchQuery::matches(std::string_view field) const {
  if (empty()) return true;
  auto key = searchKey(field);
  for (const auto& term : terms_)
    if (key.find(term) == std::string::npos) return false;
  return true;
}
bool SearchQuery::matches(const std::vector<std::string>& fields) const {
  if (empty()) return true;
  std::string buffer;
  for (const auto& field : fields) {
    buffer += field;
    buffer += ' ';
  }
  return matches(buffer);
}
}  // namespace simpleutils
