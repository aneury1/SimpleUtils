# Timer, clock and alarm components

The time model is independent of wxWidgets. All states are copyable handles
with observable snapshot reads, compatible with the existing C++17
composition system. The native backend owns one event-loop timer per
reconciler: it polls registered sources on the GUI thread at their own
refresh intervals. There are no background mutation threads.

## Timer state and UI

```cpp
#include <compose/Compose.hpp>
#include <chrono>
using namespace simpleutils::gui::compose;
using namespace std::chrono_literals;

void TimerScreen(Composer& c) {
    auto stopwatch = c.rememberStopwatch("stopwatch", 100ms);
    auto countdown = c.rememberCountdown("countdown", 30s);

    c.Column(Modifier().padding(24).gap(16), [&] {
        TimerViewOptions display;
        display.format = TimerFormat::Tenths;
        c.Timer(stopwatch, display, Modifier().fillMaxWidth().key("watch"));
        c.Timer(countdown, {}, Modifier().fillMaxWidth().key("countdown"));
    });
}
```

The complete Timer component composes themed text, progress (countdowns only)
and Start/Pause/Resume/Reset controls. Individual components may also be used:

```cpp
c.TimerText(countdown, TimerFormat::Auto);
c.TimerProgress(countdown, Modifier().fillMaxWidth(), Variant::Success);
c.TimerControls(countdown, Modifier().gap(8));
```

A countdown progress bar displays elapsed fraction (empty at the start and
full when completed). Stopwatch progress is intentionally absent.
TimerText displays remaining time for countdown and elapsed time for stopwatch.
Formats: Auto (MM:SS or HH:MM:SS), HoursMinutesSeconds, MinutesSeconds,
Tenths, Milliseconds. Positive countdown values round up to the displayed
unit so zero is not displayed prematurely.

`TimerOptions` supports mode, duration, refreshInterval, autoStart,
onFinished and onTick. For example:

```cpp
TimerOptions options;
options.mode = TimerMode::Countdown;
options.duration = 10s;
options.autoStart = true;
options.refreshInterval = 100ms;
options.onFinished = [] { /* perform an application action */ };

auto timer = c.rememberTimer("timer", options);
```

The remembered handle is scoped to the current branch; initial options are
used when the handle is created. Change callbacks on an existing handle
using setOnFinished/setOnTick. Use a new remember key or recreate the state
to configure a different duration.

Timer state API:

| Operation | Meaning |
|---|---|
| start() | Start idle, resume paused, or restart finished |
| pause() | Freeze elapsed time, preserving progress |
| reset() / stop() | Return to idle with zero elapsed |
| restart() | Reset elapsed and begin immediately |
| tick() | Sample current monotonic time and publish new state |
| snapshot() | Reactive read: elapsed, remaining, duration, status, mode |
| current() | Non-reactive read of the last published snapshot |
| setOnFinished(callback) | One callback per completed countdown run |
| setOnTick(callback) | Callback for changed running samples |

TimerClock is std::chrono::steady_clock. Late ticks compute actual elapsed
time rather than incrementing by the requested interval, avoiding scheduler
drift. Countdown completion is clamped to its duration. Refresh intervals
are clamped to 10–60000 ms.

## Use without UI

```cpp
#include <compose/time/TimerState.h>
#include <chrono>
#include <thread>
#include <iostream>

using namespace simpleutils::gui::compose;
using namespace std::chrono_literals;

int main() {
    auto timer = TimerState::countdown(5s);
    timer.setOnFinished([] { std::cout << "Finished\n"; });
    timer.start();
    while (!timer.current().finished()) {
        timer.tick();
        std::this_thread::sleep_for(100ms);
    }
}
```

In a backend application, call tick() from your existing event loop (or an
owner-thread loop as above). The state is not an autonomous worker and
snapshot/current only see the last published sample. In a UI, a remembered
state or a visible time component registers with the native driver
automatically. To drive an external timer without a visible timer widget,
call `c.observeTimer(timer)` in the composition. Equivalent observeClock
and observeAlarm functions exist.

All handles must be accessed from their owner thread, like the existing
State<T> (which is not thread-safe). To mutate UI-bound state from a worker
thread, post a callback to the GUI thread using the library's existing
post() function. Avoid callbacks that strongly capture their own timer
handle and create a reference cycle; clear such callbacks when finished.

When a time source is removed from the composition, the native driver stops
polling it. An external handle may still exist and can be manually ticked,
or rebound later; elapsed stopwatch/countdown time continues while running.
A removed remembered state is discarded when there are no other references.

## Clock

```cpp
auto clock = c.rememberClock("local-clock");

ClockOptions display;
display.format = ClockFormat::Hours24; // or Hours12
display.showSeconds = true;
c.Clock(clock, display);
```

ClockState uses std::chrono::system_clock and publishes local wall-clock
samples at second precision. The display is formatted using the operating
system's local time zone. `formatClock(time, ClockFormat::Hours12)` and
`formatLocalDateTime(time)` also work without UI.

## Alarm

```cpp
#include <compose/Platform.hpp>

// Inside a root composable:
AlarmOptions options;
options.onRing = [] { platform::ringBell(); };
auto alarm = c.rememberAlarm("morning", options);

c.Button("Set 07:30 alarm", [alarm] {
    alarm.armLocal(7, 30);
});
c.Button("Test in five seconds", [alarm] {
    alarm.armAfter(5s);
});

c.AlarmStatusView(alarm);
```

Use armAt(system_clock::time_point) for an absolute schedule, armAfter() for
a relative wall-time delay, and armLocal(hour, minute, second) for the next
local calendar occurrence. armLocal uses the host C runtime's local-time
conversion and DST normalization; for ambiguous/nonexistent DST times,
supply an explicit absolute time point if precise behavior is required.
AlarmStatus values are Idle, Armed and Fired. cancel() returns to Idle;
dismiss() acknowledges a fired alarm. onRing fires once per arm, even if a
tick arrives late. An alarm armed in the past fires on the next poll.

The alarm is **in-process**, not an operating-system scheduled alarm.
It runs while the application/owner loop is active, cannot wake a powered-off
or sleeping machine, and does not persist after process exit. The system bell
is requested once and may be muted by the OS. Use your own onRing callback
for additional audible or visual behavior.

## Examples and build

The package includes the previous image and theme functionality and these
new examples:

- `TimerGallery`: stopwatch, countdown, clock, and alarm in the same window.
- `BackendTimer`: independent countdown and alarm in a console application.
- `ClockAlarm`: standalone application using the installed SDK, with 12/24-hour
  clock, local alarm inputs, five-second test, system bell, and modal alert.

Build from the existing uiutils source repository (keep your CMake config
template, original examples and backendutils dependency):

```sh
cmake -S . -B build -DUIUTILS_BUILD_EXAMPLES=ON -DUIUTILS_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/TimerGallery
./build/bin/BackendTimer
./build/bin/ClockAlarm
```

After installing the new SDK, copy `examples/ClockAlarm` outside the library
to build a separate app via find_package(uiutils 0.1 CONFIG REQUIRED).

## Verification

TimerTests uses injectable monotonic and wall time providers so it can test
pause/resume, countdown completion, late ticks, alarm dispatch, formatting,
recomposition, and scheduler lifetimes without sleeping or opening a GUI.
The headless tests also exercise the previous image, theme and component APIs.
The native wxWidgets build and system bell depend on the target environment.
