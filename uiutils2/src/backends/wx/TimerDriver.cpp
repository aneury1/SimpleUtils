#include "TimerDriver.h"

namespace simpleutils::gui::compose::wxbackend {

TimerDriver::TimerDriver() : timer_(this) {
  Bind(wxEVT_TIMER, &TimerDriver::onTimer, this, timer_.GetId());
}

TimerDriver::~TimerDriver() {
  timer_.Stop();
  Unbind(wxEVT_TIMER, &TimerDriver::onTimer, this, timer_.GetId());
}

void TimerDriver::sync(const std::vector<detail::TickSourcePtr>& sources) {
  scheduler_.sync(sources, detail::TickScheduler::Clock::now());
  if (!busy_)
    schedule();
}

void TimerDriver::schedule() {
  const auto delay = scheduler_.nextDelay(detail::TickScheduler::Clock::now());
  timer_.Stop();
  if (delay)
    timer_.StartOnce(static_cast<int>(delay->count()));
}

void TimerDriver::onTimer(wxTimerEvent&) {
  if (busy_)
    return;
  busy_ = true;
  try {
    scheduler_.tick(detail::TickScheduler::Clock::now());
  } catch (const std::exception& e) {
    wxLogError("%s", toWx(std::string("uiutils timer: ") + e.what()));
  } catch (...) {
    wxLogError("uiutils timer: unknown callback exception");
  }
  busy_ = false;
  schedule();
}

}  // namespace simpleutils::gui::compose::wxbackend
