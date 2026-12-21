#pragma once
#include <wx/timer.h>
#include "../../time/TickScheduler.h"
#include "WxCommon.h"

namespace simpleutils::gui::compose::wxbackend {

/// One native timer per reconciler, independent of the number of registered
/// stopwatch/clock/alarm states. All updates run on the GUI event thread.
class TimerDriver final : public wxEvtHandler {
 public:
  TimerDriver();
  ~TimerDriver() override;
  void sync(const std::vector<detail::TickSourcePtr>& sources);

 private:
  void onTimer(wxTimerEvent&);
  void schedule();
  detail::TickScheduler scheduler_;
  wxTimer timer_;
  bool busy_ = false;
};

}  // namespace simpleutils::gui::compose::wxbackend
