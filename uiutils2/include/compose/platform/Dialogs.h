#pragma once
#include <compose/Composition.h>
#include <optional>

namespace simpleutils::gui::compose {

ST_COMPOSE_API void showPopup(const std::vector<MenuItem>& items);
enum class MessageKind { Info, Warning, Error, Question };

struct DialogOptions {
  std::string title;
  int width = 560;
  int height = 460;
  int minWidth = 360;
  int minHeight = 220;
  bool resizable = true;
  bool center = true;
  bool scrollRoot = false;
  Theme theme = Theme::bootstrap();
};

/// Show a modal window whose content is another Compose tree. Returns true when
/// the dialog was accepted with closeDialog(true), false when cancelled/closed.
ST_COMPOSE_API bool showDialog(const DialogOptions& options,
                               Composition::Composable root);

/// Close the dialog currently executing the callback. Must be called from a
/// callback inside showDialog; nested dialogs restore their parent context.
ST_COMPOSE_API void closeDialog(bool accepted = true);

/// Request the native application loop to terminate.
ST_COMPOSE_API void closeWindow();

/// Post a callback to the main loop; safe to call from any thread.
ST_COMPOSE_API void post(std::function<void()> callback);

ST_COMPOSE_API void showMessage(const std::string& title,
                                const std::string& text,
                                MessageKind kind = MessageKind::Info);
ST_COMPOSE_API bool showConfirm(const std::string& title,
                                const std::string& text,
                                const std::string& acceptLabel = {},
                                const std::string& cancelLabel = {},
                                bool dangerous = false);
ST_COMPOSE_API std::optional<std::string> showPrompt(
    const std::string& title, const std::string& text,
    const std::string& initial = {}, bool secret = false,
    const std::string& acceptLabel = {});
ST_COMPOSE_API std::optional<int> showSelect(
    const std::string& title, const std::string& text,
    const std::vector<std::string>& options, int selected = -1,
    const std::string& acceptLabel = {});
ST_COMPOSE_API std::optional<std::string> showFileDialog(
    const std::string& title, const std::string& defaultName,
    const std::string& wildcard, bool save, bool confirmOverwrite = true);
ST_COMPOSE_API std::optional<std::string> showFolderDialog(
    const std::string& title);

}  // namespace simpleutils::gui::compose
