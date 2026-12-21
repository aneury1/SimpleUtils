#pragma once
#include <compose/components/Text.h>
#include <compose/time/ClockState.h>

namespace simpleutils::gui::compose {

class Composer;

struct ClockOptions {
  ClockFormat format = ClockFormat::Hours24;
  bool showSeconds = true;
  TextStyle textStyle = TextStyle::Heading1;
};

class ST_COMPOSE_API ClockComponent {
  friend class Composer;
  ClockComponent() = default;

 protected:
  ~ClockComponent() = default;

 public:
  void Clock(const ClockState& clock, ClockOptions options = {},
             Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
