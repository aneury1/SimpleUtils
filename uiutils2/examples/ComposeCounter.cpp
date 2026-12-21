#include <compose/Compose.hpp>
#include "Strings.hpp"

using namespace simpleutils::gui::compose;
using simpleutils::Message;
namespace strings = compose_sample::strings;

void Counter(Composer& ui) {
  // remember keeps the same counter when Compose calls this function again.
  auto count = ui.remember("count", 0);
  // Column stacks controls vertically. Row puts the buttons side by side.
  ui.Column(Modifier().padding(24).gap(16), [&] {
    // Reading state here tells Compose what to refresh when it changes.
    ui.Heading(Message::format(strings::kCounter, count.get()), 2);
    ui.Row(Modifier().gap(8), [&] {
      // Clicks happen later, so capture the shared state handle by value.
      ui.Button(
          Message::getString(strings::kIncrement),
          [count] { count.set(count.get() + 1); }, Modifier(),
          Variant::Secondary);
      ui.Button(
          Message::getString(strings::kIncrement),
          [count] { count.set(count.get() + 1); }, Modifier(),
          Variant::Secondary);

      ui.OutlineButton(Message::getString(strings::kReset),
                       [count] { count.set(0); });
    });
  });
}

int main(int argc, char** argv) {
  // Load the example labels once, then open a window with Counter as its content.
  strings::registerStrings();
  WindowOptions window;
  window.title = Message::getString(strings::kTitle);
  window.width = window.minWidth = 380;
  window.height = window.minHeight = 220;
  return run(window, Counter, argc, argv);
}
