#include <compose/platform/Dialogs.h>
#include "DialogContext.h"
#include "Reconciler.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

namespace {
class ComposeDialog final : public wxDialog {
 public:
  ComposeDialog(wxWindow* parent, const DialogOptions& options,
                Composition::Composable root)
      : wxDialog(parent, wxID_ANY, toWx(options.title), wxDefaultPosition,
                 wxSize(options.width, options.height),
                 wxDEFAULT_DIALOG_STYLE |
                     (options.resizable ? wxRESIZE_BORDER : 0) |
                     wxTAB_TRAVERSAL),
        composition_(std::move(root)),
        reconciler_(this, options.theme, options.scrollRoot) {
    const wxColour background =
        parseColor(options.theme.bodyBackground.hex(), *wxWHITE);
    SetBackgroundColour(background);
    if (options.minWidth > 0 || options.minHeight > 0)
      SetMinSize(wxSize(std::max(0, options.minWidth),
                        std::max(0, options.minHeight)));
    wxWeakRef<ComposeDialog> weak(this);
    composition_.setScheduler([weak] {
      ComposeDialog* dialog = weak.get();
      if (!dialog)
        return;
      dialog->CallAfter([weak] {
        if (ComposeDialog* self = weak.get())
          self->recompose();
      });
    });
    Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent&) { EndModal(wxID_CANCEL); });
    composition_.render();
    reconciler_.sync(composition_.tree());
    if (options.center)
      CentreOnParent();
    Layout();
  }

  ~ComposeDialog() override { composition_.setScheduler({}); }

 private:
  void recompose() {
    if (!composition_.dirty() || !IsShown())
      return;
    try {
      composition_.render();
      reconciler_.sync(composition_.tree());
      Layout();
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("simpleutils Compose: ") + error.what()));
    }
  }

  Composition composition_;
  Reconciler reconciler_;
};

}  // namespace

bool showDialog(const DialogOptions& options, Composition::Composable root) {
  if (!wxTheApp)
    throw std::logic_error(
        "showDialog requires a running compose application.");
  auto bounds = options;
  bounds.height = std::min(bounds.height, wxGetClientDisplayRect().height - 55);
  bounds.width = std::min(bounds.width, wxGetClientDisplayRect().width - 24);
  auto dialog =
      std::make_unique<ComposeDialog>(modalParent(), bounds, std::move(root));
  dialogStack().push_back(dialog.get());
  struct Pop {
    ~Pop() { dialogStack().pop_back(); }
  } pop;
  try {
    return dialog->ShowModal() == wxID_OK;
  } catch (...) {
    throw;
  }
}

void closeDialog(bool accepted) {
  if (!dialogStack().empty()) {
    wxDialog* dialog = dialogStack().back();
    dialog->EndModal(accepted ? wxID_OK : wxID_CANCEL);
  }
}

}  // namespace simpleutils::gui::compose
