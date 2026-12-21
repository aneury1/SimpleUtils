#pragma once
#include <compose/Export.hpp>
#include <uiutils/retained/Component.hpp>
#include <uiutils/retained/controls/Input.hpp>
#include <uiutils/retained/controls/Table.hpp>
namespace simpleutils::gui::retained {
class UIUTILS_API Application {
 public:
  /// Own the event loop on the main thread. The window remains owned by the caller.
  int run(Window& root, int argc, char** argv);
  /// Show a blocking child window inside a running native application.
  bool modal(Window& root);
  static void message(const std::string& title, const std::string& text);
};
}  // namespace simpleutils::gui::retained
