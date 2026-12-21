#pragma once
#include "../Element.h"

namespace simpleutils::gui::compose::wxbackend {

class DeclarativeAlertSession;
class AlertDialogHost {
 public:
  explicit AlertDialogHost(wxWindow* owner);
  ~AlertDialogHost();
  AlertDialogHost(const AlertDialogHost&) = delete;
  AlertDialogHost& operator=(const AlertDialogHost&) = delete;
  void sync(const Node& rootNode, const Theme& theme);

 private:
  wxWindow* owner_;
  std::shared_ptr<DeclarativeAlertSession> active_;
};

}  // namespace simpleutils::gui::compose::wxbackend
