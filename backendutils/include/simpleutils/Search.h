#pragma once
#include <string>
#include <string_view>
#include <vector>
namespace simpleutils {
// Fold common Latin accents for display search. Never use as an identity key.
std::string searchKey(std::string_view text);
class SearchQuery {
 public:
  explicit SearchQuery(std::string_view text);
  bool empty() const noexcept { return terms_.empty(); }
  bool matches(std::string_view field) const;
  bool matches(const std::vector<std::string>& fields) const;

 private:
  std::vector<std::string> terms_;
};
}  // namespace simpleutils
