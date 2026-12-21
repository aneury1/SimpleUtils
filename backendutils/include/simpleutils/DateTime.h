#pragma once
#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace simpleutils {
struct Date {
  int year = 1970, month = 1, day = 1;
  static Date parse(std::string_view iso);
  std::string iso() const;
  bool valid() const noexcept;
};

// Signed Gregorian difference, end minus start. Both dates must be valid.
int daysBetween(Date start, Date end);
// Parse a zoned ISO timestamp to whole seconds. Reject out-of-range clock values.
std::optional<std::chrono::system_clock::time_point> parseTimestamp(std::string_view text);
}  // namespace simpleutils
