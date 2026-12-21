#include <compose/Platform.hpp>
#include "Reconciler.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

namespace {
long frameStyle(const WindowOptions& options) {
  long style = wxDEFAULT_FRAME_STYLE;
  if (!options.resizable)
    style &= ~(wxRESIZE_BORDER | wxMAXIMIZE_BOX);
  return style;
}

class ComposeFrame final : public wxFrame {
 public:
  ComposeFrame(const WindowOptions& options, Composition::Composable root)
      : wxFrame(nullptr, wxID_ANY, toWx(options.title), wxDefaultPosition,
                wxSize(options.width, options.height), frameStyle(options)),
        options_(options),
        composition_(std::move(root)),
        reconciler_(this, options_.theme, options_.scrollRoot) {
    const wxColour background =
        parseColor(options_.theme.bodyBackground.hex(), *wxWHITE);
    SetBackgroundColour(background);
    if (options_.minWidth > 0 || options_.minHeight > 0)
      SetMinSize(wxSize(std::max(0, options_.minWidth),
                        std::max(0, options_.minHeight)));

    wxWeakRef<ComposeFrame> weak(this);
    composition_.setScheduler([weak] {
      ComposeFrame* frame = weak.get();
      if (!frame)
        return;
      frame->CallAfter([weak] {
        if (ComposeFrame* self = weak.get())
          self->recompose();
      });
    });

    Bind(wxEVT_CLOSE_WINDOW, &ComposeFrame::OnClose, this);
    composition_.render();
    reconciler_.sync(composition_.tree());
    if (options_.center)
      Centre();
  }

  ~ComposeFrame() override { composition_.setScheduler({}); }

 private:
  void OnClose(wxCloseEvent& event) {
    if (options_.onClose) {
      auto callback = options_.onClose;
      try {
        callback();
      } catch (...) {}
    }
    event.Skip();
  }

  void recompose() {
    if (!composition_.dirty())
      return;
    try {
      composition_.render();
      reconciler_.sync(composition_.tree());
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("simpleutils Compose: ") + error.what()));
    }
  }

  WindowOptions options_;
  Composition composition_;
  Reconciler reconciler_;
};

class ComposeApp final : public wxApp {
 public:
  WindowOptions options;
  Composition::Composable root;

  bool OnInit() override {
    wxInitAllImageHandlers();
    SetAppName(
        toWx(options.appName.empty() ? "simpleutilsCompose" : options.appName));
    SetAppDisplayName(toWx(options.title));
    try {
      if (options.onStart && !options.onStart())
        return false;
      auto area = wxGetClientDisplayRect();
      options.width = std::min(options.width, area.width - 24);
      options.height = std::min(options.height, area.height - 46);
      auto* frame = new ComposeFrame(options, std::move(root));
      SetTopWindow(frame);
      frame->Show(true);
      return true;
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("simpleutils Compose: ") + error.what()));
      return false;
    }
  }
};

}  // namespace

int run(const WindowOptions& options, Composition::Composable root, int argc,
        char** argv) {
  if (wxTheApp)
    throw std::logic_error("A compose session already exists.");
  auto* app = new ComposeApp();
  app->options = options;
  app->root = std::move(root);
  wxApp::SetInstance(app);
  return wxEntry(argc, argv);
}

void closeWindow() {
  if (!wxTheApp)
    return;
  if (wxWindow* top = wxTheApp->GetTopWindow()) {
    if (top->IsShown())
      top->Close();
  }
}

void post(std::function<void()> callback) {
  if (!callback)
    return;
  if (!wxTheApp) {
    callback();
    return;
  }
  wxTheApp->CallAfter([callback = std::move(callback)]() mutable {
    try {
      callback();
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("simpleutils Compose: ") + error.what()));
    }
  });
}

}  // namespace simpleutils::gui::compose
