#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void AlarmComponent::AlarmStatusView(const AlarmState& alarm,
                                     Modifier modifier) {
  auto& c = static_cast<Composer&>(*this);
  c.observeAlarm(alarm);
  const auto state = alarm.snapshot();
  c.Column(modifier, [&] {
    if (state.armed()) {
      c.Text("Alarm: " + formatLocalDateTime(state.dueAt), TextStyle::Body,
             Modifier().key("status"));
      c.OutlineButton(
          "Cancel", [alarm] { alarm.cancel(); }, Modifier().key("action"),
          Variant::Secondary);
    } else if (state.fired()) {
      c.Alert("Alarm ringing", Variant::Warning, Modifier().key("status"));
      c.Button(
          "Dismiss alarm", [alarm] { alarm.dismiss(); },
          Modifier().key("action"));
    } else {
      c.Text("Alarm not set", TextStyle::Muted, Modifier().key("status"));
    }
  });
}

}  // namespace simpleutils::gui::compose
