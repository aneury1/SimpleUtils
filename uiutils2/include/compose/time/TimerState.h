#pragma once
#include <compose/State.h>
#include <compose/time/TickSource.h>
#include <chrono>
#include <functional>
#include <string>

namespace simpleutils::gui::compose {

class Composer;
using TimerClock = std::chrono::steady_clock;
using SteadyNow = std::function<TimerClock::time_point()>;
using Milliseconds = std::chrono::milliseconds;

enum class TimerMode { Stopwatch, Countdown };
enum class TimerStatus { Idle, Running, Paused, Finished };

struct TimerSnapshot {
  TimerMode mode = TimerMode::Stopwatch;
  TimerStatus status = TimerStatus::Idle;
  Milliseconds elapsed{0};
  Milliseconds duration{0};
  Milliseconds remaining{0};

  bool running() const noexcept { return status == TimerStatus::Running; }
  bool finished() const noexcept { return status == TimerStatus::Finished; }
  double progress() const noexcept {
    return duration.count() > 0
               ? static_cast<double>(elapsed.count()) / duration.count()
               : 0.0;
  }
  bool operator==(const TimerSnapshot& o) const noexcept {
    return mode == o.mode && status == o.status && elapsed == o.elapsed &&
           duration == o.duration && remaining == o.remaining;
  }
};

struct TimerOptions {
  TimerMode mode = TimerMode::Stopwatch;
  Milliseconds duration{0};
  Milliseconds refreshInterval{100};
  bool autoStart = false;
  std::function<void()> onFinished;
  std::function<void(const TimerSnapshot&)> onTick;
};

/// Copyable reactive timer handle. Operations are owner-thread-only like State<T>.
/// A bound UI automatically ticks it; headless callers call tick() on their loop.
class ST_COMPOSE_API TimerState {
 public:
  explicit TimerState(TimerOptions options = {}, SteadyNow now = {});
  static TimerState stopwatch(Milliseconds refresh = Milliseconds{100});
  static TimerState countdown(Milliseconds duration,
                              Milliseconds refresh = Milliseconds{100});

  TimerSnapshot snapshot() const;  // observable read
  TimerSnapshot current()
      const noexcept;  // last published value, non-observable
  void start() const;  // resumes paused; finished starts a new run
  void pause() const;
  void reset() const;  // stops and sets elapsed to zero
  void restart() const;
  void stop() const { reset(); }
  void tick() const;
  void setOnFinished(std::function<void()> callback) const;
  void setOnTick(std::function<void(const TimerSnapshot&)> callback) const;
  bool operator==(const TimerState& o) const noexcept {
    return impl_ == o.impl_;
  }

 private:
  friend class Composer;
  struct Impl;
  std::shared_ptr<Impl> impl_;
  detail::TickSourcePtr source() const;
};

enum class TimerFormat {
  Auto,
  HoursMinutesSeconds,
  MinutesSeconds,
  Tenths,
  Milliseconds
};
ST_COMPOSE_API std::string formatTimer(const TimerSnapshot&,
                                       TimerFormat format = TimerFormat::Auto);

}  // namespace simpleutils::gui::compose
