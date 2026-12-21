#include <compose/platform/ProcessLock.h>
#include "../WxCommon.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

struct ProcessLock::Impl {
  explicit Impl(const std::string& name) : checker(toWx(name)) {}
  wxSingleInstanceChecker checker;
};
ProcessLock::ProcessLock(const std::string& name) : impl_(new Impl(name)) {}
ProcessLock::~ProcessLock() {
  delete impl_;
}
bool ProcessLock::alreadyRunning() const {
  return impl_->checker.IsAnotherRunning();
}

}  // namespace simpleutils::gui::compose
