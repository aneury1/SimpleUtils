#include "simpleutils/NumberUtils.h"

#include <charconv>
#include <stdexcept>

namespace simpleutils {
std::size_t parseUnsigned(std::string_view s, int base) {
  if (s.empty() || base < 2 || base > 36) throw std::invalid_argument("Invalid unsigned number");
  size_t n = 0;
  auto r = std::from_chars(s.data(), s.data() + s.size(), n, base);
  if (r.ec != std::errc{} || r.ptr != s.data() + s.size())
    throw std::invalid_argument("Invalid unsigned number");
  return n;
}

std::size_t number(const std::string& value, int base) { return parseUnsigned(value, base); }
bool inRange(int value, int low, int high) { return low <= value && value <= high; }
}  // namespace simpleutils
