#pragma once
#include <compose/time/ClockState.h>
#include <algorithm>
#include <ctime>
#include <stdexcept>

namespace simpleutils::gui::compose::detail {

inline Milliseconds validRefresh(Milliseconds value) {
  // Limit scheduling latency and prevent busy-spinning the GUI event loop.
  return std::clamp(value, Milliseconds{10}, Milliseconds{60000});
}

inline std::tm localTime(WallClock::time_point value) {
  const auto ticks = WallClock::to_time_t(value);
  std::tm tm{};
#if defined(_WIN32)
  if (::localtime_s(&tm, &ticks) != 0)
    throw std::runtime_error("Unable to convert local time");
#else
  if (!::localtime_r(&ticks, &tm))
    throw std::runtime_error("Unable to convert local time");
#endif
  return tm;
}

}  // namespace simpleutils::gui::compose::detail
