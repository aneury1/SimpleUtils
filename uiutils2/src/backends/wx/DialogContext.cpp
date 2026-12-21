#include "DialogContext.h"

namespace simpleutils::gui::compose::wxbackend {

std::vector<wxDialog*>& dialogStack() {
  static thread_local std::vector<wxDialog*> stack;
  return stack;
}

wxWindow* modalParent() {
  if (!dialogStack().empty())
    return dialogStack().back();
  return wxTheApp ? wxTheApp->GetTopWindow() : nullptr;
}

}  // namespace simpleutils::gui::compose::wxbackend
