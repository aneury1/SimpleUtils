#include "CounterScreen.h"

using namespace simpleutils::gui::compose;

int main(int argc, char** argv) {
  WindowOptions options;
  options.appName = "ComposeCounter";
  options.title = "Compose Counter";
  options.width = 480;
  options.height = 340;
  options.minWidth = 400;
  options.minHeight = 300;

  // Change to themes::Midnight(), themes::Forest(), or Theme::bootstrap().
  options.theme = themes::Arctic();

  return run(options, counterapp::CounterScreen, argc, argv);
}
