#include <compose/Composer.h>
#include <algorithm>

namespace simpleutils::gui::compose {

void Composer::registerTickSource(detail::TickSourcePtr source) {
  auto& sources = stack_.front()->tickSources;
  if (std::find(sources.begin(), sources.end(), source) == sources.end())
    sources.push_back(std::move(source));
}

void Composer::observeTimer(const TimerState& timer) {
  (void)timer.snapshot();  // track status changes even without a visible widget
  registerTickSource(timer.source());
}
void Composer::observeClock(const ClockState& clock) {
  (void)clock.now();
  registerTickSource(clock.source());
}
void Composer::observeAlarm(const AlarmState& alarm) {
  (void)alarm.snapshot();
  registerTickSource(alarm.source());
}

TimerState Composer::rememberTimer(const std::string& key,
                                   TimerOptions options) {
  auto timer = remember<TimerState>(key, TimerState(std::move(options))).get();
  observeTimer(timer);
  return timer;
}
TimerState Composer::rememberStopwatch(const std::string& key,
                                       Milliseconds refresh) {
  TimerOptions options;
  options.refreshInterval = refresh;
  return rememberTimer(key, options);
}
TimerState Composer::rememberCountdown(const std::string& key,
                                       Milliseconds duration,
                                       Milliseconds refresh) {
  TimerOptions options;
  options.mode = TimerMode::Countdown;
  options.duration = duration;
  options.refreshInterval = refresh;
  return rememberTimer(key, options);
}
ClockState Composer::rememberClock(const std::string& key) {
  auto clock = remember<ClockState>(key, ClockState()).get();
  observeClock(clock);
  return clock;
}
AlarmState Composer::rememberAlarm(const std::string& key,
                                   AlarmOptions options) {
  auto alarm = remember<AlarmState>(key, AlarmState(std::move(options))).get();
  observeAlarm(alarm);
  return alarm;
}

}  // namespace simpleutils::gui::compose
