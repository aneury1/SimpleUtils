#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Built-in semantic icon for the convenient text-based AlertDialog overload.
/// An arbitrary composable icon (Image, Canvas, etc.) can be used via slots.
enum class AlertDialogIcon {
  None,
  Information,
  Warning,
  Error,
  Question,
  Success
};

struct AlertDialogOptions {
  std::string key = "alert-dialog";
  std::string windowTitle;
  int width = 480;
  int height = 300;
  bool resizable = true;
  bool scrollContent = true;
  bool dismissOnEscape = true;
  bool dismissOnClose = true;
  Modifier contentModifier = Modifier().padding(24).gap(16);
  AlertDialogIcon icon = AlertDialogIcon::None;
  std::string confirmLabel = "Confirm";
  std::string dismissLabel = "Dismiss";
  Variant confirmVariant = Variant::Primary;
};

/// Slots run synchronously inside the current Composition, not in a separate
/// state scope or event loop. They may compose any existing uiutils component.
struct AlertDialogSlots {
  std::function<void()> icon;
  std::function<void()> title;
  std::function<void()> text;
  std::function<void()> confirmButton;
  std::function<void()> dismissButton;
};

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API AlertDialogComponent {
  friend class Composer;
  AlertDialogComponent() = default;

 protected:
  ~AlertDialogComponent() = default;

 public:
  /// Custom slots are evaluated in the owner composition. Change state to
  /// remove the dialog; Escape and window close invoke onDismissRequest.
  /// One modal declaration per Composition; use a different key to recreate.
  void AlertDialog(const AlertDialogOptions& options,
                   std::function<void()> onDismissRequest,
                   const AlertDialogSlots& slots);
  /// Convenience alert with semantic icon and configurable action labels.
  /// Empty labels omit actions. The confirmation callback decides when to close.
  void AlertDialog(const std::string& title, const std::string& text,
                   std::function<void()> onDismissRequest,
                   std::function<void()> onConfirmation,
                   AlertDialogOptions options = {});
};

}  // namespace simpleutils::gui::compose
