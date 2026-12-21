#pragma once
#include <compose/time/TickSource.h>
#include <algorithm>
#include <exception>
#include <optional>
#include <vector>

namespace simpleutils::gui::compose::detail {

/// Toolkit-free scheduler. Maintains one deadline per active source, preserving
/// it across ordinary recompositions. Caller supplies a monotonic time point.
class TickScheduler {
 public:
  using Clock = std::chrono::steady_clock;
  using Time = Clock::time_point;
  using Delay = std::chrono::milliseconds;

  void sync(const std::vector<TickSourcePtr>& sources, Time now) {
    std::vector<Entry> next;
    for (const auto& source : sources) {
      if (!source || !source->active() ||
          std::any_of(next.begin(), next.end(),
                      [&](const Entry& e) { return e.source == source; }))
        continue;
      const auto found =
          std::find_if(entries_.begin(), entries_.end(),
                       [&](const Entry& e) { return e.source == source; });
      next.push_back(found == entries_.end()
                         ? Entry{source, now + source->interval()}
                         : *found);
    }
    entries_ = std::move(next);
  }

  std::optional<Delay> nextDelay(Time now) const {
    std::optional<Time> earliest;
    for (const auto& e : entries_)
      if (e.source->active() && (!earliest || e.due < *earliest))
        earliest = e.due;
    if (!earliest)
      return std::nullopt;
    return std::max(Delay{1}, std::chrono::ceil<Delay>(*earliest - now));
  }

  void tick(Time now) {
    if (ticking_)
      return;
    struct Guard {
      bool& busy;
      ~Guard() { busy = false; }
    } guard{ticking_};
    ticking_ = true;
    std::vector<TickSourcePtr> due;
    for (auto& e : entries_) {
      if (e.source->active() && e.due <= now) {
        // A late event produces one sample, not a backlog of callbacks.
        e.due = now + e.source->interval();
        due.push_back(e.source);
      }
    }
    std::exception_ptr error;
    for (const auto& source : due) {
      if (!source->active() ||
          std::none_of(entries_.begin(), entries_.end(),
                       [&](const Entry& e) { return e.source == source; }))
        continue;
      try {
        source->tick();
      } catch (...) {
        if (!error)
          error = std::current_exception();
      }
    }
    if (error)
      std::rethrow_exception(error);
  }

 private:
  struct Entry {
    TickSourcePtr source;
    Time due;
  };
  std::vector<Entry> entries_;
  bool ticking_ = false;
};

}  // namespace simpleutils::gui::compose::detail
