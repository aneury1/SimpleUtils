#include <compose/time/ClockState.h>
#include <iomanip>
#include <sstream>
#include "TimeCommon.h"

namespace simpleutils::gui::compose {

struct ClockState::Impl final : detail::TickSource {
  WallNow clock;
  Milliseconds refresh;
  State<WallClock::time_point> value;

  static WallClock::time_point second(WallClock::time_point t) {
    return std::chrono::time_point_cast<std::chrono::seconds>(t);
  }

  Impl(WallNow now, Milliseconds interval)
      : clock(now ? std::move(now) : WallNow([] { return WallClock::now(); })),
        refresh(detail::validRefresh(interval)),
        value(second(clock())) {}
  bool active() const noexcept override { return true; }
  Milliseconds interval() const noexcept override { return refresh; }
  void tick() override { value.set(second(clock())); }
};

ClockState::ClockState(WallNow now, Milliseconds refresh)
    : impl_(std::make_shared<Impl>(std::move(now), refresh)) {}
WallClock::time_point ClockState::now() const {
  return impl_->value.get();
}
WallClock::time_point ClockState::current() const noexcept {
  return impl_->value.value();
}
void ClockState::tick() const {
  impl_->tick();
}
detail::TickSourcePtr ClockState::source() const {
  return impl_;
}

std::string formatClock(WallClock::time_point time, ClockFormat format,
                        bool seconds) {
  const auto tm = detail::localTime(time);
  const char* pattern = format == ClockFormat::Hours12
                            ? (seconds ? "%I:%M:%S %p" : "%I:%M %p")
                            : (seconds ? "%H:%M:%S" : "%H:%M");
  std::ostringstream result;
  result << std::put_time(&tm, pattern);
  return result.str();
}

std::string formatLocalDateTime(WallClock::time_point time) {
  const auto tm = detail::localTime(time);
  std::ostringstream result;
  result << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
  return result.str();
}

}  // namespace simpleutils::gui::compose
