#pragma once
#include "Element.h"
#include "TimerDriver.h"
#include "components/AlertDialog.h"

namespace simpleutils::gui::compose::wxbackend {

class Reconciler final {
 public:
  Reconciler(wxWindow* frame, const Theme& theme, bool rootScroll = true);
  ~Reconciler();
  Reconciler(const Reconciler&) = delete;
  Reconciler& operator=(const Reconciler&) = delete;
  void sync(const Node& rootNode);
  const Theme& theme() const noexcept { return theme_; }

 private:
  wxWindow* frame_ = nullptr;
  Theme theme_;
  bool rootScroll_ = true;
  std::unique_ptr<Element> root_;
  AlertDialogHost alerts_;
  TimerDriver timers_;
};

}  // namespace simpleutils::gui::compose::wxbackend
