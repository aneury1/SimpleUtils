#pragma once
#include <compose/time/TimerState.h>
#include <chrono>
#include <functional>
#include <string>

namespace simpleutils::gui::compose {

using WallClock = std::chrono::system_clock;
using WallNow = std::function<WallClock::time_point()>;

enum class ClockFormat { Hours24, Hours12 };

/// Observable local wall-clock value (second precision).
class ST_COMPOSE_API ClockState {
 public:
  explicit ClockState(WallNow now = {},
                      Milliseconds refresh = Milliseconds{250});
  WallClock::time_point now() const;
  WallClock::time_point current() const noexcept;
  void tick() const;
  bool operator==(const ClockState& o) const noexcept {
    return impl_ == o.impl_;
  }

 private:
  friend class Composer;
  struct Impl;
  std::shared_ptr<Impl> impl_;
  detail::TickSourcePtr source() const;
};

ST_COMPOSE_API std::string formatClock(
    WallClock::time_point time, ClockFormat format = ClockFormat::Hours24,
    bool seconds = true);
ST_COMPOSE_API std::string formatLocalDateTime(WallClock::time_point time);

}  // namespace simpleutils::gui::compose
