#pragma once
#include <compose/Export.hpp>
#include <cstdint>
#include <string>
#include <string_view>

namespace simpleutils::gui::retained::core {
/// Exact monetary value. The caller chooses the currency, the scale is always 2.
class UIUTILS_API Money {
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
struct UIUTILS_API Date {
  int year = 1970, month = 1, day = 1;
  static Date parse(std::string_view iso);
  std::string iso() const;
  bool valid() const noexcept;
};
}  // namespace simpleutils::gui::retained::core
