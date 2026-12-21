#include <compose/time/AlarmState.h>
#include <stdexcept>
#include "TimeCommon.h"

namespace simpleutils::gui::compose {

struct AlarmState::Impl final : detail::TickSource {
  AlarmOptions opts;
  WallNow clock;
  State<AlarmSnapshot> value{AlarmSnapshot{}};

  Impl(AlarmOptions options, WallNow now)
      : opts(std::move(options)),
        clock(now ? std::move(now) : WallNow([] { return WallClock::now(); })) {
    opts.refreshInterval = detail::validRefresh(opts.refreshInterval);
  }

  bool active() const noexcept override { return value.value().armed(); }
  Milliseconds interval() const noexcept override {
    return opts.refreshInterval;
  }

  void tick() override {
    auto s = value.value();
    if (!s.armed())
      return;
    const auto now = clock();
    if (now < s.dueAt)
      return;
    s.status = AlarmStatus::Fired;
    s.firedAt = now;
    auto callback = opts.onRing;
    value.set(s);
    if (callback)
      callback();
  }
};

AlarmState::AlarmState(AlarmOptions options, WallNow now)
    : impl_(std::make_shared<Impl>(std::move(options), std::move(now))) {}
AlarmSnapshot AlarmState::snapshot() const {
  return impl_->value.get();
}
AlarmSnapshot AlarmState::current() const noexcept {
  return impl_->value.value();
}
void AlarmState::armAt(WallClock::time_point due) const {
  impl_->value.set(AlarmSnapshot{AlarmStatus::Armed, due, {}});
}
void AlarmState::armAfter(Milliseconds delay) const {
  if (delay < Milliseconds::zero())
    throw std::invalid_argument("Alarm delay must not be negative");
  const auto now = impl_->clock();
  const auto maxDelay =
      std::chrono::duration_cast<Milliseconds>(WallClock::duration::max());
  if (delay > maxDelay)
    throw std::invalid_argument("Alarm delay exceeds supported time range");
  const auto delta = std::chrono::duration_cast<WallClock::duration>(delay);
  if (now > WallClock::time_point::max() - delta)
    throw std::invalid_argument("Alarm delay exceeds supported time range");
  armAt(now + delta);
}
void AlarmState::armLocal(int hour, int minute, int second) const {
  if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 ||
      second > 59)
    throw std::invalid_argument("Invalid alarm local time");
  const auto now = impl_->clock();
  auto tm = detail::localTime(now);
  tm.tm_hour = hour;
  tm.tm_min = minute;
  tm.tm_sec = second;
  tm.tm_isdst = -1;
  auto convert = [](std::tm value) {
    const auto t = std::mktime(&value);
    if (t == static_cast<std::time_t>(-1))
      throw std::runtime_error("Unable to schedule local alarm");
    return WallClock::from_time_t(t);
  };
  auto target = convert(tm);
  if (target <= now) {
    ++tm.tm_mday;  // advance the local calendar, not a fixed 24-hour duration
    target = convert(tm);
  }
  armAt(target);
}
void AlarmState::cancel() const {
  impl_->value.set(AlarmSnapshot{});
}
void AlarmState::dismiss() const {
  if (current().fired())
    cancel();
}
void AlarmState::tick() const {
  impl_->tick();
}
void AlarmState::setOnRing(std::function<void()> callback) const {
  impl_->opts.onRing = std::move(callback);
}
detail::TickSourcePtr AlarmState::source() const {
  return impl_;
}

}  // namespace simpleutils::gui::compose
