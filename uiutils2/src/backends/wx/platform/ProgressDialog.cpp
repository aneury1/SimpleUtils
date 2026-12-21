#include <compose/platform/ProgressDialog.h>
#include "../DialogContext.h"
#include "../WxCommon.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

struct ProgressDialog::Impl {
  Impl(const std::string& title, const std::string& message, int maximum,
       bool abortable)
      : dialog(new wxProgressDialog(
            toWx(title), toWx(message), maximum, modalParent(),
            wxPD_APP_MODAL | wxPD_ELAPSED_TIME | wxPD_AUTO_HIDE |
                (abortable ? wxPD_CAN_ABORT : 0))) {}
  ~Impl() { delete dialog; }
  wxProgressDialog* dialog = nullptr;
  bool cancelled = false;
};
ProgressDialog::ProgressDialog(const std::string& title,
                               const std::string& message, int maximum,
                               bool abortable)
    : impl_(new Impl(title, message, maximum, abortable)) {}
ProgressDialog::~ProgressDialog() {
  delete impl_;
}
bool ProgressDialog::update(int value, const std::string& message) {
  const bool ok = impl_->dialog->Update(value, toWx(message));
  if (!ok)
    impl_->cancelled = true;
  return ok;
}
bool ProgressDialog::pulse(const std::string& message) {
  const bool ok = impl_->dialog->Pulse(toWx(message));
  if (!ok)
    impl_->cancelled = true;
  return ok;
}
bool ProgressDialog::cancelled() const {
  return impl_->cancelled;
}

}  // namespace simpleutils::gui::compose
