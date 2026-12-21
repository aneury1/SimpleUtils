#pragma once
#include <compose/components/Text.h>
#include <compose/time/TimerState.h>

namespace simpleutils::gui::compose {

class Composer;

struct TimerViewOptions {
  TimerFormat format = TimerFormat::Auto;
  TextStyle textStyle = TextStyle::Heading1;
  Variant progressVariant = Variant::Primary;
  bool showProgress = true;
  bool showControls = true;
};

/// Composed timer widgets. They use the existing themed Text, ProgressBar,
/// Button and layout components rather than creating toolkit-specific widgets.
class ST_COMPOSE_API TimerComponent {
  friend class Composer;
  TimerComponent() = default;

 protected:
  ~TimerComponent() = default;

 public:
  void TimerText(const TimerState& timer,
                 TimerFormat format = TimerFormat::Auto, Modifier modifier = {},
                 TextStyle style = TextStyle::Heading1);
  void TimerProgress(const TimerState& timer, Modifier modifier = {},
                     Variant variant = Variant::Primary);
  void TimerControls(const TimerState& timer, Modifier modifier = {});
  void Timer(const TimerState& timer, TimerViewOptions options = {},
             Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
