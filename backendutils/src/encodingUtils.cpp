#include "simpleutils/encodingUtils.h"

#include <openssl/evp.h>

#include <climits>
#include <stdexcept>

namespace simpleutils {
std::string base64Encode(const std::uint8_t* data, std::size_t size) {
  if (!size) return {};
  if (!data || size > (INT_MAX / 4) * 3) throw std::invalid_argument("Invalid Base64 input");
  std::string encoded(4 * ((size + 2) / 3) + 1, '\0');
  const auto count = EVP_EncodeBlock(reinterpret_cast<unsigned char*>(encoded.data()), data,
                                     static_cast<int>(size));
  if (count < 1) throw std::runtime_error("Cannot encode Base64");
  encoded.resize(static_cast<std::size_t>(count));
  return encoded;
}

std::vector<std::uint8_t> base64Decode(std::string_view encoded) {
  if (encoded.empty()) return {};
  if (encoded.size() > INT_MAX || encoded.size() % 4 != 0 ||
      encoded.find_first_not_of(
          "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=") !=
          std::string_view::npos)
    throw std::invalid_argument("Invalid Base64");
  std::vector<std::uint8_t> result(encoded.size() / 4 * 3);
  const auto decoded =
      EVP_DecodeBlock(result.data(), reinterpret_cast<const unsigned char*>(encoded.data()),
                      static_cast<int>(encoded.size()));
  const auto padding = encoded.back() != '=' ? 0 : encoded[encoded.size() - 2] == '=' ? 2 : 1;
  if (decoded <= padding) throw std::invalid_argument("Invalid Base64 padding");
  result.resize(static_cast<std::size_t>(decoded - padding));
  if (base64Encode(result) != encoded) throw std::invalid_argument("Non-canonical Base64");
  return result;
}
}  // namespace simpleutils
