#include <chrono>
#include <compose/Compose.hpp>
#include <compose/Platform.hpp>

using namespace simpleutils::gui::compose;
using namespace std::chrono_literals;

int main(int argc, char** argv) {
  WindowOptions options;
  options.title = "Clock & Alarm";
  options.width = 540;
  options.height = 520;
  options.minWidth = 440;
  options.minHeight = 400;
  options.theme = themes::Midnight();

  return run(
      options,
      [](Composer& c) {
        auto clock = c.rememberClock("clock");
        AlarmOptions alarmOptions;
        alarmOptions.onRing = [] {
          platform::ringBell();
        };
        auto alarm = c.rememberAlarm("alarm", alarmOptions);
        auto hour = c.remember<int>("hour", 8);
        auto minute = c.remember<int>("minute", 0);
        auto second = c.remember<int>("second", 0);
        auto use24Hour = c.remember<bool>("24hour", true);

        c.Column(Modifier().fillMaxWidth().padding(24).gap(16), [&] {
          c.Card(Modifier().fillMaxWidth(), CardDefaults::filled(), [&] {
            c.Column(Modifier().gap(8), [&] {
              c.Heading("Local time", 2);
              ClockOptions display;
              display.format =
                  use24Hour.get() ? ClockFormat::Hours24 : ClockFormat::Hours12;
              c.Clock(clock, display);
              c.Checkbox("24-hour clock", use24Hour.get(),
                         [use24Hour](bool v) { use24Hour.set(v); });
            });
          });
          c.OutlinedCard(Modifier().fillMaxWidth(), [&] {
            c.Column(Modifier().gap(12), [&] {
              c.Heading("Set alarm", 2);
              c.Row(Modifier().fillMaxWidth().gap(12), [&] {
                c.Column(Modifier().weight(1).gap(4), [&] {
                  c.Text("Hour");
                  c.IntegerField(hour.get(), 0, 23,
                                 [hour](int n) { hour.set(n); });
                });
                c.Column(Modifier().weight(1).gap(4), [&] {
                  c.Text("Minute");
                  c.IntegerField(minute.get(), 0, 59,
                                 [minute](int n) { minute.set(n); });
                });
                c.Column(Modifier().weight(1).gap(4), [&] {
                  c.Text("Second");
                  c.IntegerField(second.get(), 0, 59,
                                 [second](int n) { second.set(n); });
                });
              });
              c.Button(
                  "Set alarm",
                  [alarm, hour, minute, second] {
                    alarm.armLocal(hour.get(), minute.get(), second.get());
                  },
                  Modifier().fillMaxWidth());
              c.OutlineButton("Test in 5 seconds",
                              [alarm] { alarm.armAfter(5s); });
              c.AlarmStatusView(alarm, Modifier().gap(8));
            });
          });
        });

        if (alarm.snapshot().fired()) {
          AlertDialogOptions dialog;
          dialog.key = "ringing";
          dialog.icon = AlertDialogIcon::Warning;
          dialog.confirmLabel = "Dismiss";
          dialog.dismissLabel.clear();
          c.AlertDialog(
              "Alarm ringing", "Your alarm time has arrived.",
              [alarm] { alarm.dismiss(); }, [alarm] { alarm.dismiss(); },
              dialog);
        }
      },
      argc, argv);
}
