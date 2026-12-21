#include "Reconciler.h"
#include "components/MenuBar.h"

namespace simpleutils::gui::compose::wxbackend {

Reconciler::Reconciler(wxWindow* frame, const Theme& theme, bool rootScroll)
    : frame_(frame), theme_(theme), rootScroll_(rootScroll), alerts_(frame) {}

Reconciler::~Reconciler() = default;

void Reconciler::sync(const Node& rootNode) {
  if (rootNode.hasTheme)
    theme_ = rootNode.theme;
  g_fontFamily = theme_.fontFamily;
  if (!root_) {
    root_ = createElement(frame_, NodeKind::Column, true, rootScroll_);
    auto* frameSizer = new wxBoxSizer(wxVERTICAL);
    frameSizer->Add(root_->outerWindow(), 1, wxEXPAND);
    frame_->SetSizer(frameSizer);
  }
  const wxColour background = parseColor(theme_.bodyBackground.hex(), *wxWHITE);
  frame_->SetBackgroundColour(background);
  root_->update(rootNode, theme_, background, true);
  if (auto* viewport = dynamic_cast<wxScrolledWindow*>(root_->outerWindow())) {
    viewport->FitInside();
    viewport->Layout();
  }
  applyMenus(frame_, rootNode);
  frame_->Layout();
  frame_->Refresh();
  timers_.sync(rootNode.tickSources);
  alerts_.sync(rootNode, theme_);
}

}  // namespace simpleutils::gui::compose::wxbackend
