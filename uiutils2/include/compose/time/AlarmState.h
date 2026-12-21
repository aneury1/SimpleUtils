#pragma once
#include <compose/time/ClockState.h>

namespace simpleutils::gui::compose {

enum class AlarmStatus { Idle, Armed, Fired };

struct AlarmSnapshot {
  AlarmStatus status = AlarmStatus::Idle;
  WallClock::time_point dueAt{};
  WallClock::time_point firedAt{};
  bool armed() const noexcept { return status == AlarmStatus::Armed; }
  bool fired() const noexcept { return status == AlarmStatus::Fired; }
  bool operator==(const AlarmSnapshot& o) const noexcept {
    return status == o.status && dueAt == o.dueAt && firedAt == o.firedAt;
  }
};

struct AlarmOptions {
  Milliseconds refreshInterval{100};
  std::function<void()> onRing;
};

/// One-shot wall-clock alarm. Fires once per arm, even if a tick is late.
/// The alarm is in-process; it cannot wake the OS or run after app exit.
class ST_COMPOSE_API AlarmState {
 public:
  explicit AlarmState(AlarmOptions options = {}, WallNow now = {});
  AlarmSnapshot snapshot() const;
  AlarmSnapshot current() const noexcept;
  void armAt(WallClock::time_point due) const;
  void armAfter(Milliseconds delay) const;
  /// Schedule the next occurrence of the specified local time.
  void armLocal(int hour, int minute, int second = 0) const;
  void cancel() const;
  void dismiss() const;
  void tick() const;
  void setOnRing(std::function<void()> callback) const;
  bool operator==(const AlarmState& o) const noexcept {
    return impl_ == o.impl_;
  }

 private:
  friend class Composer;
  struct Impl;
  std::shared_ptr<Impl> impl_;
  detail::TickSourcePtr source() const;
};

}  // namespace simpleutils::gui::compose
