#pragma once
#include <cstddef>
#include <string>
#include <string_view>

namespace simpleutils {
// Parse an unsigned number in base 2..36. Reject signs, whitespace and trailing data.
std::size_t parseUnsigned(std::string_view text, int base = 10);
std::size_t number(const std::string& value, int base = 10);
bool inRange(int value, int low, int high);
}  // namespace simpleutils
