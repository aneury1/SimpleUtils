#pragma once
#include <compose/Modifier.h>
#include <compose/time/AlarmState.h>

namespace simpleutils::gui::compose {

class Composer;

class ST_COMPOSE_API AlarmComponent {
  friend class Composer;
  AlarmComponent() = default;

 protected:
  ~AlarmComponent() = default;

 public:
  /// Shows the scheduled time, armed/idle status or a dismissible ringing alert.
  void AlarmStatusView(const AlarmState& alarm, Modifier modifier = {});
  void Alarm(const AlarmState& alarm, Modifier modifier = {}) {
    AlarmStatusView(alarm, std::move(modifier));
  }
};

}  // namespace simpleutils::gui::compose
