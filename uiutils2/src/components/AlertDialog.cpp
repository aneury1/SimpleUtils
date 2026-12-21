#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void AlertDialogComponent::AlertDialog(const AlertDialogOptions& options,
                                       std::function<void()> onDismissRequest,
                                       const AlertDialogSlots& slots) {
  auto& compose = static_cast<Composer&>(*this);
  if (options.key.empty())
    throw std::invalid_argument("AlertDialog requires a non-empty key");
  if (!onDismissRequest)
    throw std::invalid_argument("AlertDialog requires onDismissRequest");
  Node* root = compose.stack_.front();
  if (!root->dialogs.empty())
    throw std::logic_error(
        "Only one AlertDialog may be visible per Composition");

  Node dialog;
  dialog.kind = NodeKind::AlertDialog;
  dialog.key = options.key;
  dialog.modifier = options.contentModifier;
  dialog.alertDialogOptions = options;
  dialog.onDismissRequest = std::move(onDismissRequest);
  const std::string path = compose.paths_.back() + "/@dialog:" + options.key;
  compose.paths_.push_back(path);
  try {
    compose.stack_.push_back(&dialog);
  } catch (...) {
    compose.paths_.pop_back();
    throw;
  }
  try {
    if (slots.icon) {
      compose.Row(Modifier().fillMaxWidth().key("icon"), [&] {
        compose.Spacer(Modifier().weight(1));
        slots.icon();
        compose.Spacer(Modifier().weight(1));
      });
    }
    if (slots.title)
      compose.Column(Modifier().key("title"), slots.title);
    if (slots.text)
      compose.Column(Modifier().key("text"), slots.text);
    if (slots.dismissButton || slots.confirmButton) {
      compose.Row(
          Modifier().fillMaxWidth().gap(spacing::sm).key("actions"), [&] {
            compose.Spacer(Modifier().weight(1));
            if (slots.dismissButton)
              compose.Column(Modifier().key("dismiss"), slots.dismissButton);
            if (slots.confirmButton)
              compose.Column(Modifier().key("confirm"), slots.confirmButton);
          });
    }
  } catch (...) {
    compose.stack_.pop_back();
    compose.paths_.pop_back();
    throw;
  }
  compose.stack_.pop_back();
  compose.paths_.pop_back();
  if (!root->dialogs.empty())
    throw std::logic_error("Nested AlertDialog declarations are not supported");
  root->dialogs.push_back(std::move(dialog));
}

void AlertDialogComponent::AlertDialog(const std::string& title,
                                       const std::string& text,
                                       std::function<void()> onDismissRequest,
                                       std::function<void()> onConfirmation,
                                       AlertDialogOptions options) {
  auto& compose = static_cast<Composer&>(*this);
  AlertDialogSlots slots;
  if (options.windowTitle.empty())
    options.windowTitle = title;
  if (!title.empty())
    slots.title = [&] {
      compose.Heading(title, 2);
    };
  if (!text.empty())
    slots.text = [&] {
      compose.Text(text, TextStyle::Body);
    };
  if (options.icon != AlertDialogIcon::None) {
    slots.icon = [&] {
      const char* symbol = "i";
      Variant variant = Variant::Info;
      switch (options.icon) {
        case AlertDialogIcon::Warning:
          symbol = "!";
          variant = Variant::Warning;
          break;
        case AlertDialogIcon::Error:
          symbol = "!";
          variant = Variant::Danger;
          break;
        case AlertDialogIcon::Question:
          symbol = "?";
          variant = Variant::Primary;
          break;
        case AlertDialogIcon::Success:
          symbol = "+";
          variant = Variant::Success;
          break;
        default:
          break;
      }
      compose.Badge(symbol, variant, Modifier().padding(8, 12).radius(20));
    };
  }
  if (!options.dismissLabel.empty()) {
    slots.dismissButton = [&] {
      compose.OutlineButton(options.dismissLabel, onDismissRequest,
                            Modifier().minWidth(96), Variant::Secondary);
    };
  }
  if (!options.confirmLabel.empty() && onConfirmation) {
    slots.confirmButton = [&] {
      compose.Button(options.confirmLabel, onConfirmation,
                     Modifier().minWidth(96), options.confirmVariant);
    };
  }
  // Slots are evaluated synchronously before this function returns.
  // Button callbacks are copied by Button/OutlineButton into the tree.
  AlertDialog(options, onDismissRequest, slots);
}

}  // namespace simpleutils::gui::compose
