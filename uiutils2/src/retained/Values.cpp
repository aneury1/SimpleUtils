#include <charconv>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <uiutils/retained/Values.hpp>
namespace simpleutils::gui::retained::core {
namespace {
std::string trim(std::string_view s) {
  constexpr auto blanks = " \r\n\t\v\f";
  auto start = s.find_first_not_of(blanks);
  if (start == s.npos)
    return {};
  return std::string(s.substr(start, s.find_last_not_of(blanks) - start + 1));
}
}  // namespace
using Limits = std::numeric_limits<std::int64_t>;
Money Money::parse(std::string_view input) {
  auto s = trim(input);
  bool negative = !s.empty() && s.front() == '-';
  if (negative)
    s.erase(0, 1);
  const auto pos = s.find_first_of(".,");
  if (s.empty() || pos == 0 ||
      (pos != s.npos && (pos + 1 == s.size() || s.size() - pos > 3)))
    throw std::invalid_argument("Importe inválido.");
  if (pos != s.npos) {
    s.erase(pos, 1);
    if (s.size() == pos + 1)
      s += '0';
  } else
    s += "00";
  if (s.find_first_not_of("0123456789") != s.npos)
    throw std::invalid_argument("Importe inválido.");
  if (negative)
    s.insert(s.begin(), '-');
  std::int64_t v = 0;
  auto r = std::from_chars(s.data(), s.data() + s.size(), v);
  if (r.ec != std::errc{} || r.ptr != s.data() + s.size())
    throw std::out_of_range("Importe fuera de rango.");
  return fromCents(v);
}
std::string Money::str() const {
  const auto mag =
      amount < 0 ? std::uint64_t(-(amount + 1)) + 1 : std::uint64_t(amount);
  return (amount < 0 ? "-" : "") + std::to_string(mag / 100) + "." +
         (mag % 100 < 10 ? "0" : "") + std::to_string(mag % 100);
}
Money Money::operator+(Money other) const {
  auto b = other.amount;
  if ((b > 0 && amount > Limits::max() - b) ||
      (b < 0 && amount < Limits::min() - b))
    throw std::overflow_error("Suma fuera de rango.");
  return fromCents(amount + b);
}
Money Money::operator-(Money other) const {
  auto b = other.amount;
  if ((b < 0 && amount > Limits::max() + b) ||
      (b > 0 && amount < Limits::min() + b))
    throw std::overflow_error("Resta fuera de rango.");
  return fromCents(amount - b);
}
bool Date::valid() const noexcept {
  constexpr int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
  return year > 0 && year <= 9999 && month >= 1 && month <= 12 && day >= 1 &&
         day <= days[month] + (month == 2 && leap);
}
Date Date::parse(std::string_view s) {
  if (s.size() != 10 || s[4] != '-' || s[7] != '-')
    throw std::invalid_argument("Use AAAA-MM-DD.");
  auto num = [s](int offset, int len) {
    auto t = s.substr(offset, len);
    if (t.find_first_not_of("0123456789") != t.npos)
      throw std::invalid_argument("Fecha inválida.");
    return std::stoi(std::string(t));
  };
  Date d{num(0, 4), num(5, 2), num(8, 2)};
  if (!d.valid())
    throw std::invalid_argument("Fecha inválida.");
  return d;
}
std::string Date::iso() const {
  if (!valid())
    throw std::invalid_argument("Fecha inválida.");
  std::ostringstream s;
  s.imbue(std::locale::classic());
  s << std::setfill('0') << std::setw(4) << year << '-' << std::setw(2) << month
    << '-' << std::setw(2) << day;
  return s.str();
}
}  // namespace simpleutils::gui::retained::core
