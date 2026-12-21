#include <chrono>
#include <compose/Compose.hpp>
#include <compose/Platform.hpp>

using namespace simpleutils::gui::compose;
using namespace std::chrono_literals;

int main(int argc, char** argv) {
  WindowOptions options;
  options.title = "Timer, Clock and Alarm";
  options.width = 720;
  options.height = 800;
  options.minWidth = 540;
  options.minHeight = 440;
  options.theme = themes::Arctic();

  return run(
      options,
      [](Composer& c) {
        auto stopwatch = c.rememberStopwatch("stopwatch", 100ms);
        auto countdown = c.rememberCountdown("countdown", 30s);
        auto clock = c.rememberClock("local-clock");

        AlarmOptions alarmOptions;
        alarmOptions.onRing = [] {
          platform::ringBell();
        };
        auto alarm = c.rememberAlarm("alarm", alarmOptions);
        auto hours = c.remember<int>("alarm-hour", 8);
        auto minutes = c.remember<int>("alarm-minute", 0);
        auto seconds = c.remember<int>("alarm-second", 0);

        c.Column(Modifier().fillMaxWidth().padding(24).gap(16), [&] {
          c.Card(Modifier().fillMaxWidth().key("clock"), CardDefaults::filled(),
                 [&] {
                   c.Column(Modifier().gap(8), [&] {
                     c.Heading("Local clock", 2);
                     c.Clock(clock);
                   });
                 });

          c.Heading("Stopwatch", 2);
          TimerViewOptions stopwatchOptions;
          stopwatchOptions.format = TimerFormat::Tenths;
          c.Timer(stopwatch, stopwatchOptions,
                  Modifier().fillMaxWidth().key("stopwatch-timer"));

          c.Heading("30-second countdown", 2);
          c.Timer(countdown, {},
                  Modifier().fillMaxWidth().key("countdown-timer"));
          if (countdown.snapshot().finished())
            c.Alert("Countdown complete", Variant::Success);

          c.Heading("Alarm", 2);
          c.OutlinedCard(Modifier().fillMaxWidth().key("alarm-card"), [&] {
            c.Column(Modifier().gap(12), [&] {
              c.Row(Modifier().gap(12), [&] {
                c.Column(Modifier().weight(1).gap(4), [&] {
                  c.Text("Hour");
                  c.IntegerField(
                      hours.get(), 0, 23, [hours](int n) { hours.set(n); },
                      Modifier().fillMaxWidth());
                });
                c.Column(Modifier().weight(1).gap(4), [&] {
                  c.Text("Minute");
                  c.IntegerField(
                      minutes.get(), 0, 59,
                      [minutes](int n) { minutes.set(n); },
                      Modifier().fillMaxWidth());
                });
                c.Column(Modifier().weight(1).gap(4), [&] {
                  c.Text("Second");
                  c.IntegerField(
                      seconds.get(), 0, 59,
                      [seconds](int n) { seconds.set(n); },
                      Modifier().fillMaxWidth());
                });
              });
              c.Row(Modifier().gap(8), [&] {
                c.Button("Set local alarm", [alarm, hours, minutes, seconds] {
                  alarm.armLocal(hours.get(), minutes.get(), seconds.get());
                });
                c.OutlineButton("Test in 5 seconds",
                                [alarm] { alarm.armAfter(5s); });
              });
              c.AlarmStatusView(alarm, Modifier().gap(8).key("alarm-status"));
            });
          });
        });

        if (alarm.snapshot().fired()) {
          AlertDialogOptions dialog;
          dialog.key = "alarm-ringing";
          dialog.icon = AlertDialogIcon::Warning;
          dialog.confirmLabel = "Dismiss";
          dialog.dismissLabel.clear();
          c.AlertDialog(
              "Alarm", "Your scheduled alarm is ringing.",
              [alarm] { alarm.dismiss(); }, [alarm] { alarm.dismiss(); },
              dialog);
        }
      },
      argc, argv);
}
