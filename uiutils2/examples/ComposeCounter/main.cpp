#include <compose/Compose.hpp>
using namespace simpleutils::gui::compose;
int main(int argc, char** argv) {
  WindowOptions o;
  o.title = "Compose Counter";
  o.width = 520;
  o.height = 420;
  return run(
      o,
      [](Composer& c) {
        auto count = c.remember<int>("count", 0);
        c.Column(Modifier().padding(24).gap(16), [&] {
          c.Heading("Counter");
          c.Text(std::to_string(count.get()), TextStyle::Heading2);
          c.Button("Increment", [count] { count.set(count.value() + 1); });
          c.OutlineButton("Reset", [count] { count.set(0); });
        });
      },
      argc, argv);
}
