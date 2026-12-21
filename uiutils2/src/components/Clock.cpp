#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void ClockComponent::Clock(const ClockState& clock, ClockOptions options,
                           Modifier modifier) {
  auto& c = static_cast<Composer&>(*this);
  c.observeClock(clock);
  c.Text(formatClock(clock.now(), options.format, options.showSeconds),
         options.textStyle, std::move(modifier));
}

}  // namespace simpleutils::gui::compose
