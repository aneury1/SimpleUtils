#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace simpleutils {
std::string base64Encode(const std::uint8_t* data, std::size_t size);
inline std::string base64Encode(const std::vector<std::uint8_t>& data) {
  return base64Encode(data.data(), data.size());
}
// Canonical padded Base64 with no embedded whitespace.
std::vector<std::uint8_t> base64Decode(std::string_view encoded);
}  // namespace simpleutils
