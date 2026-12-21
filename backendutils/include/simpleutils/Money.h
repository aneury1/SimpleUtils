#pragma once
#include <cstdint>
#include <string>
#include <string_view>

namespace simpleutils {

class Money {
  std::int64_t amount = 0;

 public:
  static Money fromCents(std::int64_t cents) noexcept {
    Money result;
    result.amount = cents;
    return result;
  }
  static Money parse(std::string_view text);
  std::int64_t cents() const noexcept { return amount; }
  std::string str() const;
  Money operator+(Money other) const;
  Money operator-(Money other) const;
  bool operator==(Money other) const noexcept { return amount == other.amount; }
};

}  // namespace simpleutils
