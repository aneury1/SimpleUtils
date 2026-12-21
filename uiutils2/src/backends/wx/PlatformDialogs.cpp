#include <compose/platform/Dialogs.h>
#include "DialogContext.h"
#include "WxCommon.h"
#include "components/MenuBar.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

void showPopup(const std::vector<MenuItem>& items) {
  if (auto parent = modalParent()) {
    wxMenu popup;
    appendMenuItems(&popup, items);
    parent->PopupMenu(&popup);
  }
}

namespace {
std::string defaultAcceptLabel(const std::string& value) {
  return value.empty() ? "Aceptar" : value;
}
std::string defaultCancelLabel(const std::string& value) {
  return value.empty() ? "Cancelar" : value;
}

DialogOptions dialogOptions(const std::string& title, int width, int height,
                            bool resizable) {
  DialogOptions options;
  options.title = title;
  options.width = width;
  options.height = height;
  options.resizable = resizable;
  return options;
}
}  // namespace

void showMessage(const std::string& title, const std::string& text,
                 MessageKind kind) {
  const bool error = kind == MessageKind::Error;
  const bool warning = kind == MessageKind::Warning;
  const int lines =
      1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
  DialogOptions options =
      dialogOptions(title, 560, std::clamp(210 + lines * 30, 210, 620), true);
  showDialog(options, [text, error, warning](Composer& c) {
    c.Column(Modifier().padding(spacing::lg).gap(spacing::md).weight(1), [&] {
      c.Scroll(Modifier().weight(1), [&] {
        c.Alert(text, error     ? Variant::Danger
                      : warning ? Variant::Warning
                                : Variant::Info);
      });
      c.Row(Modifier().fillMaxWidth(), [&] {
        c.Spacer(Modifier().weight(1));
        c.Button(
            "Aceptar", [] { closeDialog(true); }, Modifier().minWidth(110),
            Variant::Primary);
      });
    });
  });
}

bool showConfirm(const std::string& title, const std::string& text,
                 const std::string& acceptLabel, const std::string& cancelLabel,
                 bool dangerous) {
  bool accepted = false;
  const int lines =
      1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
  DialogOptions options =
      dialogOptions(title, 600, std::clamp(220 + lines * 30, 220, 640), true);
  showDialog(options, [&, text, acceptLabel, cancelLabel,
                       dangerous](Composer& c) {
    c.Column(Modifier().padding(spacing::lg).gap(spacing::md).weight(1), [&] {
      c.Scroll(Modifier().weight(1), [&] {
        c.Alert(text, dangerous ? Variant::Warning : Variant::Info);
      });
      c.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
        c.Spacer(Modifier().weight(1));
        c.OutlineButton(
            defaultCancelLabel(cancelLabel), [&] { closeDialog(false); },
            Modifier().minWidth(110), Variant::Secondary);
        c.Button(
            defaultAcceptLabel(acceptLabel),
            [&] {
              accepted = true;
              closeDialog(true);
            },
            Modifier().minWidth(110),
            dangerous ? Variant::Danger : Variant::Primary);
      });
    });
  });
  return accepted;
}

std::optional<std::string> showPrompt(const std::string& title,
                                      const std::string& text,
                                      const std::string& initial, bool secret,
                                      const std::string& acceptLabel) {
  std::optional<std::string> result;
  const int lines =
      1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
  DialogOptions options =
      dialogOptions(title, 620, std::clamp(250 + lines * 18, 250, 680), false);
  showDialog(options, [&, text, initial, secret, acceptLabel](Composer& c) {
    auto value = c.remember<std::string>("prompt-value", initial);
    auto submit = [&, value] {
      result = value.value();
      closeDialog(true);
    };
    c.Column(Modifier().padding(spacing::lg).gap(spacing::md).weight(1), [&] {
      c.Scroll(Modifier().weight(1), [&] { c.Text(text); });
      c.TextField(
          value.get(), [value](const std::string& next) { value.set(next); },
          {}, Modifier().fillMaxWidth().autoFocus().onSubmit(submit), secret);
      c.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
        c.Spacer(Modifier().weight(1));
        c.OutlineButton(
            "Cancelar", [] { closeDialog(false); }, Modifier().minWidth(110),
            Variant::Secondary);
        c.Button(defaultAcceptLabel(acceptLabel), submit,
                 Modifier().minWidth(110), Variant::Primary);
      });
    });
  });
  return result;
}

std::optional<int> showSelect(const std::string& title, const std::string& text,
                              const std::vector<std::string>& options,
                              int selected, const std::string& acceptLabel) {
  std::optional<int> result;
  const int rows = std::max(1, static_cast<int>(options.size()));
  DialogOptions dialog =
      dialogOptions(title, 640, std::clamp(280 + rows * 44, 280, 760), false);
  showDialog(dialog, [&, text, options, selected, acceptLabel](Composer& c) {
    auto choice = c.remember<int>("select-value", selected >= 0 ? selected : 0);
    c.Column(Modifier().padding(spacing::lg).gap(spacing::sm).weight(1), [&] {
      c.Scroll(Modifier().fillMaxWidth().weight(1).gap(spacing::sm), [&] {
        c.Text(text, Modifier().fillMaxWidth());
        c.Column(Modifier().fillMaxWidth().gap(spacing::xs), [&] {
          for (int i = 0; i < static_cast<int>(options.size()); ++i) {
            const bool active = i == choice.get();
            c.Button(
                options[static_cast<std::size_t>(i)],
                [choice, i] { choice.set(i); },
                Modifier().fillMaxWidth().key("option-" + std::to_string(i)),
                active ? Variant::Primary : Variant::Light);
          }
        });
      });
      c.Row(Modifier().fillMaxWidth(), [&] {
        c.Spacer(Modifier().weight(1));
        c.OutlineButton(
            "Cancelar", [] { closeDialog(false); }, Modifier().minWidth(110),
            Variant::Secondary);
        c.Button(
            defaultAcceptLabel(acceptLabel),
            [&, choice] {
              if (!options.empty())
                result = choice.get();
              closeDialog(true);
            },
            Modifier().minWidth(110), Variant::Primary);
      });
    });
  });
  return result;
}

std::optional<std::string> showFileDialog(const std::string& title,
                                          const std::string& defaultName,
                                          const std::string& wildcard,
                                          bool save, bool confirmOverwrite) {
  long style = save ? wxFD_SAVE : (wxFD_OPEN | wxFD_FILE_MUST_EXIST);
  if (save && confirmOverwrite)
    style |= wxFD_OVERWRITE_PROMPT;
  wxFileDialog dialog(
      modalParent(), toWx(title), wxEmptyString, toWx(defaultName),
      toWx(wildcard.empty() ? "Todos los archivos (*.*)|*.*" : wildcard),
      style);
  if (dialog.ShowModal() != wxID_OK)
    return std::nullopt;
  return fromWx(dialog.GetPath());
}

std::optional<std::string> showFolderDialog(const std::string& title) {
  wxDirDialog dialog(modalParent(), toWx(title), wxEmptyString,
                     wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
  if (dialog.ShowModal() != wxID_OK)
    return std::nullopt;
  return fromWx(dialog.GetPath());
}

}  // namespace simpleutils::gui::compose
