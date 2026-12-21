#include "simpleutils/Money.h"

#include <charconv>
#include <limits>
#include <stdexcept>

#include "simpleutils/stringUtils.h"

namespace simpleutils {

using Limits = std::numeric_limits<std::int64_t>;

Money Money::parse(std::string_view input) {
  auto s = trim(input);
  bool negative = !s.empty() && s.front() == '-';
  if (negative) s.erase(0, 1);
  const auto pos = s.find_first_of(".,");
  if (s.empty() || pos == 0 || (pos != s.npos && (pos + 1 == s.size() || s.size() - pos > 3)))
    throw std::invalid_argument("Importe inválido.");
  if (pos != s.npos) {
    s.erase(pos, 1);
    if (s.size() == pos + 1) s += '0';
  } else
    s += "00";
  if (s.find_first_not_of("0123456789") != s.npos) throw std::invalid_argument("Importe inválido.");
  if (negative) s.insert(s.begin(), '-');
  std::int64_t v = 0;
  auto r = std::from_chars(s.data(), s.data() + s.size(), v);
  if (r.ec != std::errc{} || r.ptr != s.data() + s.size())
    throw std::out_of_range("Importe fuera de rango.");
  return fromCents(v);
}

std::string Money::str() const {
  const auto mag = amount < 0 ? std::uint64_t(-(amount + 1)) + 1 : std::uint64_t(amount);
  return (amount < 0 ? "-" : "") + std::to_string(mag / 100) + "." + (mag % 100 < 10 ? "0" : "") +
         std::to_string(mag % 100);
}

Money Money::operator+(Money other) const {
  auto b = other.amount;
  if ((b > 0 && amount > Limits::max() - b) || (b < 0 && amount < Limits::min() - b))
    throw std::overflow_error("Suma fuera de rango.");
  return fromCents(amount + b);
}

Money Money::operator-(Money other) const {
  auto b = other.amount;
  if ((b < 0 && amount > Limits::max() + b) || (b > 0 && amount < Limits::min() + b))
    throw std::overflow_error("Resta fuera de rango.");
  return fromCents(amount - b);
}
}  // namespace simpleutils
