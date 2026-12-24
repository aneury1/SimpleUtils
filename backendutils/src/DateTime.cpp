#include "simpleutils/DateTime.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "simpleutils/stringUtils.h"

namespace simpleutils {
namespace {
bool IsLeapYear(int year) { return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0); }
int DaysInMonth(int year, int month) {
  static constexpr int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return lengths[month - 1] + (month == 2 && IsLeapYear(year) ? 1 : 0);
}
int SerialDay(Date date) {
  const int priorYear = date.year - 1;
  int days = 365 * priorYear + priorYear / 4 - priorYear / 100 + priorYear / 400 + date.day;
  for (int month = 1; month < date.month; ++month) days += DaysInMonth(date.year, month);
  return days;
}
}  // namespace

int daysBetween(Date start, Date end) {
  if (!start.valid() || !end.valid()) throw std::invalid_argument("Fecha inválida.");
  return SerialDay(end) - SerialDay(start);
}

bool Date::valid() const noexcept {
  return year > 0 && year <= 9999 && month >= 1 && month <= 12 && day >= 1 &&
         day <= DaysInMonth(year, month);
}

Date Date::parse(std::string_view s) {
  if (s.size() != 10 || s[4] != '-' || s[7] != '-') throw std::invalid_argument("Use AAAA-MM-DD.");
  auto num = [s](int offset, int len) {
    auto t = s.substr(offset, len);
    if (!isAsciiDigits(t)) throw std::invalid_argument("Fecha inválida.");
    return std::stoi(std::string(t));
  };
  Date d{num(0, 4), num(5, 2), num(8, 2)};
  if (!d.valid()) throw std::invalid_argument("Fecha inválida.");
  return d;
}

std::string Date::iso() const {
  if (!valid()) throw std::invalid_argument("Fecha inválida.");
  std::ostringstream s;
  s.imbue(std::locale::classic());
  s << std::setfill('0') << std::setw(4) << year << '-' << std::setw(2) << month << '-'
    << std::setw(2) << day;
  return s.str();
}

std::optional<std::chrono::system_clock::time_point> parseTimestamp(std::string_view timestamp) {
  using namespace std::chrono;
  if (timestamp.size() < 20 || timestamp[10] != 'T' || timestamp[13] != ':' || timestamp[16] != ':')
    return {};
  Date date;
  try {
    date = Date::parse(timestamp.substr(0, 10));
  } catch (const std::invalid_argument&) {
    return {};
  }
  const auto parseNumber = [](std::string_view value) {
    return value.size() == 2 && isAsciiDigits(value) ? (value[0] - '0') * 10 + value[1] - '0' : -1;
  };
  const auto hour = parseNumber(timestamp.substr(11, 2));
  const auto minute = parseNumber(timestamp.substr(14, 2));
  const auto second = parseNumber(timestamp.substr(17, 2));
  if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) return {};
  auto zone = timestamp.substr(19);
  if (!zone.empty() && zone.front() == '.') {
    zone.remove_prefix(1);
    const auto end = zone.find_first_not_of("0123456789");
    if (end == 0 || end == std::string_view::npos) return {};
    zone.remove_prefix(end);
  }
  int offset = 0;
  if (zone != "Z") {
    if (zone.size() != 6 || (zone[0] != '+' && zone[0] != '-') || zone[3] != ':') return {};
    const auto zoneHour = parseNumber(zone.substr(1, 2));
    const auto zoneMinute = parseNumber(zone.substr(4, 2));
    if (zoneHour < 0 || zoneHour > 23 || zoneMinute < 0 || zoneMinute > 59) return {};
    offset = (zoneHour * 60 + zoneMinute) * (zone[0] == '+' ? 1 : -1);
  }
  const auto delta = seconds(static_cast<std::int64_t>(daysBetween(Date{}, date)) * 86400 +
                             hour * 3600 + minute * 60 + second - offset * 60);
  if (delta < duration_cast<seconds>(system_clock::duration::min()) ||
      delta > duration_cast<seconds>(system_clock::duration::max()))
    return {};
  return system_clock::time_point(duration_cast<system_clock::duration>(delta));
}
}  // namespace simpleutils
