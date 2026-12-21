#include "AlertDialog.h"
#include "../DialogContext.h"

namespace simpleutils::gui::compose::wxbackend {

wxSize alertDialogSize(const AlertDialogOptions& options) {
  const wxRect area = wxGetClientDisplayRect();
  const int maxWidth = std::max(1, area.width - 24);
  const int maxHeight = std::max(1, area.height - 55);
  return wxSize(
      std::clamp(options.width, std::min(300, maxWidth), maxWidth),
      std::clamp(options.height, std::min(180, maxHeight), maxHeight));
}

/// Renders the detached node tree produced by the owner's Composition.
/// There is deliberately no second Composition: dialog content participates
/// in the same state tracking and reconciliation as the parent window.
class DeclarativeAlertWindow final : public wxDialog {
 public:
  DeclarativeAlertWindow(wxWindow* parent, const Node& node, const Theme& theme)
      : wxDialog(parent, wxID_ANY,
                 toWx(node.alertDialogOptions.windowTitle.empty()
                          ? "Alert"
                          : node.alertDialogOptions.windowTitle),
                 wxDefaultPosition, alertDialogSize(node.alertDialogOptions),
                 wxDEFAULT_DIALOG_STYLE |
                     (node.alertDialogOptions.resizable ? wxRESIZE_BORDER : 0) |
                     wxTAB_TRAVERSAL) {
    // Escape and title-bar close send requests to application state,
    // rather than letting wxDialog end the modal loop independently.
    SetEscapeId(wxID_NONE);
    SetAffirmativeId(wxID_NONE);
    Bind(wxEVT_CHAR_HOOK, &DeclarativeAlertWindow::OnCharHook, this);
    Bind(wxEVT_CLOSE_WINDOW, &DeclarativeAlertWindow::OnClose, this);

    root_ = createElement(this, NodeKind::Column, true,
                          node.alertDialogOptions.scrollContent);
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(root_->outerWindow(), 1, wxEXPAND);
    SetSizer(sizer);

    const wxSize size = alertDialogSize(node.alertDialogOptions);
    SetMinSize(wxSize(std::min(300, size.x), std::min(180, size.y)));
    sync(node, theme);
    CentreOnParent();
  }

  void sync(const Node& node, const Theme& theme) {
    options_ = node.alertDialogOptions;
    onDismissRequest_ = node.onDismissRequest;
    SetTitle(
        toWx(options_.windowTitle.empty() ? "Alert" : options_.windowTitle));
    const wxColour background =
        parseColor(theme.bodyBackground.hex(), *wxWHITE);
    SetBackgroundColour(background);

    // A non-scrolling dialog can honor its explicit container background
    // through the existing root container modifier. Scrolling roots
    // inherit the same theme and modifier as ordinary Compose containers.
    g_fontFamily = theme.fontFamily;
    root_->update(node, theme, background, true);
    Layout();
    if (auto* viewport =
            dynamic_cast<wxScrolledWindow*>(root_->outerWindow())) {
      viewport->FitInside();
      viewport->Layout();
    }
    Refresh();
  }

 private:
  void requestDismiss() {
    // Do not invoke recursively if a callback opens another native event
    // loop. A callback may deliberately keep the dialog visible.
    if (requestingDismiss_ || !onDismissRequest_)
      return;
    requestingDismiss_ = true;
    auto callback = onDismissRequest_;
    struct Guard {
      wxWeakRef<DeclarativeAlertWindow> window;
      ~Guard() {
        if (auto* live = window.get())
          live->requestingDismiss_ = false;
      }
    } guard{wxWeakRef<DeclarativeAlertWindow>(this)};
    try {
      callback();
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("uiutils AlertDialog: ") + error.what()));
    } catch (...) {
      wxLogError("uiutils AlertDialog: unknown dismissal callback error");
    }
  }

  void OnCharHook(wxKeyEvent& event) {
    if (event.GetKeyCode() == WXK_ESCAPE) {
      if (options_.dismissOnEscape && !event.IsAutoRepeat())
        requestDismiss();
      return;
    }
    event.Skip();
  }

  void OnClose(wxCloseEvent& event) {
    if (!event.CanVeto()) {
      // A forced OS/application shutdown cannot be vetoed.
      if (IsModal())
        EndModal(wxID_CANCEL);
      else
        event.Skip();
      return;
    }
    event.Veto();
    if (options_.dismissOnClose)
      requestDismiss();
  }

  AlertDialogOptions options_;
  std::function<void()> onDismissRequest_;
  bool requestingDismiss_ = false;
  std::unique_ptr<Element> root_;
};

/// A session is retained by the scheduled callback while ShowModal is running.
/// The owner can remove its node (or be destroyed) during the nested native
/// event loop without destroying the session on the active C++ stack.
class DeclarativeAlertSession final
    : public std::enable_shared_from_this<DeclarativeAlertSession> {
 public:
  DeclarativeAlertSession(wxWindow* owner, const Node& node, const Theme& theme)
      : owner_(owner), node_(node), theme_(theme) {}

  const std::string& key() const noexcept { return node_.key; }

  void schedule() {
    wxWindow* owner = owner_.get();
    if (!owner || owner->IsBeingDeleted())
      return;
    std::weak_ptr<DeclarativeAlertSession> weak = shared_from_this();
    // Never start a nested event loop during composition or initial
    // frame construction. The owner will have finished its current sync
    // and shown its window by the time this callback executes.
    owner->CallAfter([weak] {
      if (auto session = weak.lock())
        session->present();
    });
  }

  void update(const Node& node, const Theme& theme) {
    node_ = node;
    theme_ = theme;
    if (auto* window = window_.get()) {
      if (!cancelled_ && !window->IsBeingDeleted())
        window->sync(node_, theme_);
    }
  }

  void cancel() {
    cancelled_ = true;
    if (auto* window = window_.get()) {
      if (!window->IsBeingDeleted() && window->IsModal())
        window->EndModal(wxID_CANCEL);
    }
  }

 private:
  void present() {
    auto* owner = owner_.get();
    if (cancelled_ || started_ || !owner || owner->IsBeingDeleted())
      return;
    started_ = true;
    try {
      auto* dialog = new DeclarativeAlertWindow(owner, node_, theme_);
      window_ = wxWeakRef<DeclarativeAlertWindow>(dialog);
      // Use a weak reference for cleanup, as a parent destroyed by
      // application shutdown can also destroy its child dialog.
      struct Cleanup {
        wxWeakRef<DeclarativeAlertWindow> window;
        ~Cleanup() {
          if (auto* dialog = window.get()) {
            if (!dialog->IsBeingDeleted())
              dialog->Destroy();
          }
        }
      } cleanup{wxWeakRef<DeclarativeAlertWindow>(dialog)};

      dialogStack().push_back(dialog);
      struct RemoveFromStack {
        wxDialog* dialog;
        ~RemoveFromStack() {
          auto& stack = dialogStack();
          const auto found = std::find(stack.begin(), stack.end(), dialog);
          if (found != stack.end())
            stack.erase(found);
        }
      } remove{dialog};

      if (!cancelled_)
        dialog->ShowModal();
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("uiutils AlertDialog: ") + error.what()));
    }
    window_ = wxWeakRef<DeclarativeAlertWindow>();
  }

  wxWeakRef<wxWindow> owner_;
  wxWeakRef<DeclarativeAlertWindow> window_;
  Node node_;
  Theme theme_;
  bool cancelled_ = false;
  bool started_ = false;
};

AlertDialogHost::AlertDialogHost(wxWindow* owner) : owner_(owner) {}

AlertDialogHost::~AlertDialogHost() {
  if (active_)
    active_->cancel();
}

void AlertDialogHost::sync(const Node& rootNode, const Theme& theme) {
  const Node* wanted =
      rootNode.dialogs.empty() ? nullptr : &rootNode.dialogs.front();
  if (active_ && (!wanted || active_->key() != wanted->key)) {
    active_->cancel();
    active_.reset();
  }
  if (!wanted)
    return;
  if (active_) {
    active_->update(*wanted, theme);
  } else {
    active_ = std::make_shared<DeclarativeAlertSession>(owner_, *wanted, theme);
    active_->schedule();
  }
}

}  // namespace simpleutils::gui::compose::wxbackend
