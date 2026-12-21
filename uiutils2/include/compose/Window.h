#pragma once
#include <compose/Composition.h>

namespace simpleutils::gui::compose {

struct WindowOptions {
  std::string title = "simpleutils Compose";
  std::string appName = "simpleutilsCompose";
  int width = 980;
  int height = 760;
  int minWidth = 520;
  int minHeight = 400;
  bool resizable = true;
  bool center = true;
  bool scrollRoot = true;
  Theme theme = Theme::bootstrap();
  std::function<void()> onClose;
  std::function<bool()> onStart;
};

/// Run the native application loop with the given composable window root.
/// Must be called from the main thread; throws if a native application already exists.
ST_COMPOSE_API int run(const WindowOptions& options,
                       Composition::Composable root, int argc, char** argv);

}  // namespace simpleutils::gui::compose
