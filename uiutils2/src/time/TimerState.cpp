#include <compose/time/TimerState.h>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include "TimeCommon.h"

namespace simpleutils::gui::compose {

struct TimerState::Impl final : detail::TickSource {
  TimerOptions opts;
  SteadyNow now;
  State<TimerSnapshot> value;
  TimerClock::time_point anchor{};
  Milliseconds base{0};

  static TimerSnapshot initial(const TimerOptions& o) {
    if (o.mode == TimerMode::Countdown && o.duration <= Milliseconds::zero())
      throw std::invalid_argument("Countdown duration must be positive");
    TimerSnapshot s;
    s.mode = o.mode;
    s.duration = s.mode == TimerMode::Countdown ? o.duration : Milliseconds{0};
    s.remaining = s.duration;
    return s;
  }

  Impl(TimerOptions o, SteadyNow clock)
      : opts(std::move(o)),
        now(clock ? std::move(clock)
                  : SteadyNow([] { return TimerClock::now(); })),
        value(initial(opts)) {
    opts.refreshInterval = detail::validRefresh(opts.refreshInterval);
  }

  bool active() const noexcept override { return value.value().running(); }
  Milliseconds interval() const noexcept override {
    return opts.refreshInterval;
  }

  TimerSnapshot calculate() const {
    auto s = value.value();
    const auto diff =
        std::max(Milliseconds{0},
                 std::chrono::duration_cast<Milliseconds>(now() - anchor));
    // Saturate to avoid overflow for very large manually injected clocks.
    const auto max = Milliseconds::max();
    const auto elapsed = diff > max - base ? max : base + diff;
    s.elapsed = std::max(s.elapsed, elapsed);
    if (s.mode == TimerMode::Countdown) {
      s.elapsed = std::min(s.elapsed, s.duration);
      s.remaining = s.duration - s.elapsed;
      if (s.remaining == Milliseconds::zero())
        s.status = TimerStatus::Finished;
    }
    return s;
  }

  void publish(TimerSnapshot s, bool notifyTick) {
    const auto previous = value.value();
    if (s == previous)
      return;
    const bool finished = !previous.finished() && s.finished();
    auto onTick = opts.onTick;
    auto onFinished = opts.onFinished;
    value.set(s);
    // Completion is published before callbacks; reentrant reset/restart
    // does not cause a duplicate completion for this run.
    if (finished && onFinished)
      onFinished();
    if (notifyTick && onTick)
      onTick(s);
  }

  void start() {
    auto s = value.value();
    if (s.running())
      return;
    if (s.finished())
      s = initial(opts);
    anchor = now();
    base = s.elapsed;
    s.status = TimerStatus::Running;
    value.set(s);
  }

  void restart() {
    auto s = initial(opts);
    anchor = now();
    base = Milliseconds{0};
    s.status = TimerStatus::Running;
    value.set(s);
  }

  void pause() {
    if (!active())
      return;
    auto s = calculate();
    if (!s.finished()) {
      base = s.elapsed;
      s.status = TimerStatus::Paused;
    }
    publish(s, false);
  }

  void reset() {
    base = Milliseconds{0};
    value.set(initial(opts));
  }

  void tick() override {
    if (active())
      publish(calculate(), true);
  }
};

TimerState::TimerState(TimerOptions options, SteadyNow now)
    : impl_(std::make_shared<Impl>(std::move(options), std::move(now))) {
  if (impl_->opts.autoStart)
    impl_->start();
}
TimerState TimerState::stopwatch(Milliseconds refresh) {
  TimerOptions o;
  o.refreshInterval = refresh;
  return TimerState(o);
}
TimerState TimerState::countdown(Milliseconds duration, Milliseconds refresh) {
  TimerOptions o;
  o.mode = TimerMode::Countdown;
  o.duration = duration;
  o.refreshInterval = refresh;
  return TimerState(o);
}
TimerSnapshot TimerState::snapshot() const {
  return impl_->value.get();
}
TimerSnapshot TimerState::current() const noexcept {
  return impl_->value.value();
}
void TimerState::start() const {
  impl_->start();
}
void TimerState::pause() const {
  impl_->pause();
}
void TimerState::reset() const {
  impl_->reset();
}
void TimerState::restart() const {
  impl_->restart();
}
void TimerState::tick() const {
  impl_->tick();
}
void TimerState::setOnFinished(std::function<void()> cb) const {
  impl_->opts.onFinished = std::move(cb);
}
void TimerState::setOnTick(std::function<void(const TimerSnapshot&)> cb) const {
  impl_->opts.onTick = std::move(cb);
}
detail::TickSourcePtr TimerState::source() const {
  return impl_;
}

std::string formatTimer(const TimerSnapshot& s, TimerFormat format) {
  const auto duration =
      s.mode == TimerMode::Countdown ? s.remaining : s.elapsed;
  const auto ms = std::max<Milliseconds::rep>(0, duration.count());
  const int unit = format == TimerFormat::Tenths         ? 100
                   : format == TimerFormat::Milliseconds ? 1
                                                         : 1000;
  // Ceil a positive countdown so it never shows zero before completion.
  const auto units =
      ms / unit + (s.mode == TimerMode::Countdown && ms % unit != 0 ? 1 : 0);
  const auto perSecond = 1000 / unit;
  const auto seconds = units / perSecond;
  const bool hours = format == TimerFormat::HoursMinutesSeconds ||
                     (format != TimerFormat::MinutesSeconds && seconds >= 3600);
  std::ostringstream result;
  result << std::setfill('0');
  if (hours)
    result << std::setw(2) << seconds / 3600 << ':';
  result << std::setw(2) << (hours ? (seconds / 60) % 60 : seconds / 60) << ':'
         << std::setw(2) << seconds % 60;
  if (unit == 100)
    result << '.' << units % 10;
  if (unit == 1)
    result << '.' << std::setw(3) << units % 1000;
  return result.str();
}

}  // namespace simpleutils::gui::compose
