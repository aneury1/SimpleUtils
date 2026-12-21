#include <cassert>
#include <chrono>
#include <compose/Compose.hpp>
#include <iostream>
#include <stdexcept>
#include "../src/time/TickScheduler.h"

using namespace simpleutils::gui::compose;
using namespace std::chrono_literals;

namespace {
void timerStateTests() {
  TimerClock::time_point now{};
  int completion = 0, ticks = 0;
  TimerOptions opts;
  opts.mode = TimerMode::Countdown;
  opts.duration = 3s;
  opts.onFinished = [&] {
    ++completion;
  };
  opts.onTick = [&](const TimerSnapshot&) {
    ++ticks;
  };
  TimerState timer(opts, [&] { return now; });
  assert(timer.current().status == TimerStatus::Idle &&
         timer.current().remaining == 3s);
  timer.start();
  now += 900ms;
  timer.tick();
  assert(timer.current().elapsed == 900ms &&
         timer.current().remaining == 2100ms);
  assert(formatTimer(timer.current()) == "00:03");
  assert(formatTimer(timer.current(), TimerFormat::Tenths) == "00:02.1");
  assert(ticks == 1);
  timer.tick();
  assert(ticks == 1);  // same clock sample
  timer.pause();
  now += 5s;
  timer.tick();
  assert(timer.current().elapsed == 900ms && !timer.current().running());
  timer.start();
  now += 2099ms;
  timer.tick();
  assert(timer.current().remaining == 1ms &&
         formatTimer(timer.current()) == "00:01");
  now += 15s;  // delayed event: clamp instead of accumulating lost ticks
  timer.tick();
  assert(timer.current().finished() && timer.current().elapsed == 3s &&
         timer.current().remaining == 0ms && completion == 1 &&
         formatTimer(timer.current()) == "00:00");
  timer.tick();
  assert(completion == 1);
  timer.start();
  assert(timer.current().running() && timer.current().elapsed == 0ms);
  now += 3s;
  timer.pause();  // pause at/after due also reports completion
  assert(timer.current().finished() && completion == 2);
  timer.reset();
  assert(timer.current().status == TimerStatus::Idle &&
         timer.current().remaining == 3s);
  timer.restart();
  assert(timer.current().running());
  timer.stop();
  assert(timer.current().status == TimerStatus::Idle);

  TimerState watch(TimerOptions{}, [&] { return now; });
  watch.start();
  now += 3661789ms;
  watch.tick();
  assert(formatTimer(watch.current()) == "01:01:01");
  assert(formatTimer(watch.current(), TimerFormat::MinutesSeconds) == "61:01");
  assert(formatTimer(watch.current(), TimerFormat::Milliseconds) ==
         "01:01:01.789");
  watch.pause();
  now += 55s;
  watch.start();
  now += 1s;
  watch.tick();
  assert(watch.current().elapsed == 3662789ms);
  bool invalid = false;
  try {
    (void)TimerState::countdown(0ms);
  } catch (const std::invalid_argument&) {
    invalid = true;
  }
  assert(invalid);
  TimerOptions autoStart;
  autoStart.autoStart = true;
  TimerState immediate(autoStart, [&] { return now; });
  assert(immediate.current().running());
}

void wallClockTests() {
  WallClock::time_point now{std::chrono::seconds{1700000000}};
  ClockState clock([&] { return now; });
  const auto original = clock.current();
  now += 500ms;
  clock.tick();
  assert(clock.current() == original);
  now += 500ms;
  clock.tick();
  assert(clock.current() == original + 1s);
  assert(formatClock(clock.current()).size() == 8);
  assert(!formatClock(clock.current(), ClockFormat::Hours12).empty());

  int ring = 0;
  AlarmOptions opts;
  opts.onRing = [&] {
    ++ring;
  };
  AlarmState alarm(opts, [&] { return now; });
  alarm.armAfter(2s);
  now += 1999ms;
  alarm.tick();
  assert(alarm.current().armed() && ring == 0);
  now += 10s;  // missed poll still rings once
  alarm.tick();
  alarm.tick();
  assert(alarm.current().fired() && ring == 1 &&
         alarm.current().firedAt == now);
  alarm.dismiss();
  assert(alarm.current().status == AlarmStatus::Idle);
  alarm.armAfter(1s);
  alarm.cancel();
  now += 2s;
  alarm.tick();
  assert(ring == 1);
  alarm.armAt(now - 1s);
  alarm.tick();
  assert(ring == 2);
  alarm.armLocal(8, 30, 0);
  assert(alarm.current().dueAt > now &&
         formatClock(alarm.current().dueAt) == "08:30:00");
  bool invalid = false;
  try {
    alarm.armLocal(25, 0);
  } catch (const std::invalid_argument&) {
    invalid = true;
  }
  assert(invalid);
}

void compositionTests() {
  TimerClock::time_point now{};
  TimerOptions o;
  o.mode = TimerMode::Countdown;
  o.duration = 5s;
  TimerState external(o, [&] { return now; });
  State<bool> visible(true);
  Composition composition([&](Composer& c) {
    auto clock = c.rememberClock("clock");
    c.Clock(clock, {}, Modifier().key("clock-text"));
    auto alarm = c.rememberAlarm("alarm");
    c.AlarmStatusView(alarm, Modifier().key("alarm-status"));
    if (visible.get()) {
      c.observeTimer(external);
      c.TimerText(external, TimerFormat::Auto, Modifier().key("time"));
      c.TimerProgress(external, Modifier().key("progress"));
      c.TimerControls(external, Modifier().key("buttons"));
    }
  });
  composition.render();
  assert(composition.tree().tickSources.size() ==
         3);  // multiple widgets, one source
  auto sources = composition.tree().tickSources;  // identity across renders
  assert(composition.tree().find("time")->text == "00:05");
  external.start();
  assert(composition
             .dirty());  // observer exists even without an explicit text read
  composition.render();
  now += 2s;
  external.tick();
  assert(composition.dirty());
  composition.render();
  assert(composition.tree().find("time")->text == "00:03");
  assert(composition.tree().find("progress")->progress == 400);
  assert(composition.tree().tickSources == sources);
  visible.set(false);
  composition.render();
  assert(composition.tree().tickSources.size() == 2 &&
         !composition.tree().find("time"));
  now += 500ms;
  external.tick();
  assert(!composition.dirty());

  // Hidden timer: binding itself observes state and activates native scheduling.
  Composition hidden([&](Composer& c) { c.observeTimer(external); });
  hidden.render();
  external.reset();
  assert(hidden.dirty());
  hidden.render();
  assert(hidden.tree().tickSources.size() == 1);
}

struct FakeTask : detail::TickSource {
  bool enabled = true;
  Milliseconds period{100};
  int calls = 0;
  std::function<void()> callback;
  bool active() const noexcept override { return enabled; }
  Milliseconds interval() const noexcept override { return period; }
  void tick() override {
    ++calls;
    if (callback)
      callback();
  }
};

void schedulerTests() {
  detail::TickScheduler scheduler;
  detail::TickScheduler::Time now{};
  auto fast = std::make_shared<FakeTask>();
  auto slow = std::make_shared<FakeTask>();
  slow->period = 250ms;
  scheduler.sync({fast, fast, slow}, now);
  assert(scheduler.nextDelay(now) == 100ms);
  now += 50ms;
  scheduler.sync({fast, slow}, now);  // unrelated render must keep deadlines
  assert(scheduler.nextDelay(now) == 50ms);
  now += 50ms;
  scheduler.tick(now);
  assert(fast->calls == 1 && slow->calls == 0);
  now += 1000ms;
  scheduler.tick(now);
  assert(fast->calls == 2 && slow->calls == 1);  // no backlog
  scheduler.sync({slow}, now);
  now += 300ms;
  scheduler.tick(now);
  assert(fast->calls == 2 && slow->calls == 2);
  slow->enabled = false;
  assert(!scheduler.nextDelay(now));
  scheduler.sync({}, now);
}
}  // namespace

int main() {
  timerStateTests();
  wallClockTests();
  compositionTests();
  schedulerTests();
  std::cout << "Timer, clock, alarm, composition and scheduler tests passed\n";
}
