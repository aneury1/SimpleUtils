#include "CounterScreen.h"

#include <iostream>
#include <stdexcept>
#include <string>

using namespace simpleutils::gui::compose;

namespace {
void require(bool ok, const char* message) {
  if (!ok)
    throw std::runtime_error(message);
}

const Node& find(const Composition& c, const char* key) {
  const auto* node = c.tree().find(key);
  require(node != nullptr, "Missing component");
  return *node;
}

void expectCount(const Composition& c, int expected) {
  require(find(c, "count").text == std::to_string(expected),
          "Incorrect counter value");
}

void click(Composition& c, const char* key) {
  auto callback = find(c, key).onClick;
  require(static_cast<bool>(callback), "Missing button callback");
  callback();
  c.render();
}
}  // namespace

int main() {
  try {
    Composition composition(counterapp::CounterScreen);
    composition.render();
    expectCount(composition, 0);
    require(!find(composition, "reset").modifier.isEnabled,
            "Reset should be disabled at zero");

    click(composition, "increment");
    expectCount(composition, 1);
    click(composition, "increment");
    expectCount(composition, 2);
    click(composition, "decrement");
    expectCount(composition, 1);
    require(find(composition, "reset").modifier.isEnabled,
            "Reset should be enabled");
    click(composition, "reset");
    expectCount(composition, 0);
    click(composition, "decrement");
    expectCount(composition, -1);

    // A forced render does not reset remembered state.
    composition.invalidate();
    composition.render();
    expectCount(composition, -1);

    click(composition, "reset");
    expectCount(composition, 0);
    std::cout << "Counter tests passed\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "Counter test failed: " << e.what() << '\n';
    return 1;
  }
}
