#include "CounterScreen.h"

#include <limits>
#include <string>

namespace counterapp {

using namespace simpleutils::gui::compose;

void CounterScreen(Composer& c) {
  // The value survives recompositions. Changing it schedules a UI update.
  auto count = c.remember<int>("counter", 0);
  const int value = count.get();

  c.Column(Modifier().fillMaxWidth().padding(24).gap(16), [&] {
    c.Heading("Counter", 1);

    c.Card(Modifier().fillMaxWidth().key("counter-card"), [&] {
      c.Column(Modifier().fillMaxWidth().gap(12), [&] {
        c.Text("Current count", TextStyle::Muted);
        c.Heading(std::to_string(value), 1, Modifier().key("count"));

        c.Row(Modifier().fillMaxWidth().gap(8), [&] {
          c.OutlineButton(
              "-  Decrement",
              [count] {
                count.update([](int v) {
                  return v > std::numeric_limits<int>::min() ? v - 1 : v;
                });
              },
              Modifier()
                  .weight(1)
                  .key("decrement")
                  .enabled(value > std::numeric_limits<int>::min()),
              Variant::Secondary);

          c.Button(
              "+  Increment",
              [count] {
                count.update([](int v) {
                  return v < std::numeric_limits<int>::max() ? v + 1 : v;
                });
              },
              Modifier()
                  .weight(1)
                  .key("increment")
                  .enabled(value < std::numeric_limits<int>::max()));
        });

        c.OutlineButton(
            "Reset", [count] { count.set(0); },
            Modifier().fillMaxWidth().key("reset").enabled(value != 0),
            Variant::Secondary);
      });
    });
  });
}

}  // namespace counterapp
