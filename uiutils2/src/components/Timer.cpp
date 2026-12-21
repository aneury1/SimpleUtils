#include <compose/Composer.h>
#include <algorithm>
#include <cmath>

namespace simpleutils::gui::compose {

void TimerComponent::TimerText(const TimerState& timer, TimerFormat format,
                               Modifier modifier, TextStyle style) {
  auto& c = static_cast<Composer&>(*this);
  c.observeTimer(timer);
  c.Text(formatTimer(timer.snapshot(), format), style, std::move(modifier));
}

void TimerComponent::TimerProgress(const TimerState& timer, Modifier modifier,
                                   Variant variant) {
  auto& c = static_cast<Composer&>(*this);
  c.observeTimer(timer);
  const auto s = timer.snapshot();
  if (s.mode != TimerMode::Countdown)
    return;
  const auto value =
      static_cast<int>(std::lround(std::clamp(s.progress(), 0.0, 1.0) * 1000));
  c.ProgressBar(value, 1000, variant, std::move(modifier));
}

void TimerComponent::TimerControls(const TimerState& timer, Modifier modifier) {
  auto& c = static_cast<Composer&>(*this);
  c.observeTimer(timer);
  const auto s = timer.snapshot();
  c.Row(modifier, [&] {
    if (s.running())
      c.Button(
          "Pause", [timer] { timer.pause(); }, Modifier().key("toggle"),
          Variant::Primary);
    else {
      const char* text = s.status == TimerStatus::Paused ? "Resume"
                         : s.finished()                  ? "Restart"
                                                         : "Start";
      c.Button(
          text, [timer] { timer.start(); }, Modifier().key("toggle"),
          Variant::Primary);
    }
    c.OutlineButton(
        "Reset", [timer] { timer.reset(); },
        Modifier().key("reset").enabled(s.status != TimerStatus::Idle),
        Variant::Secondary);
  });
}

void TimerComponent::Timer(const TimerState& timer, TimerViewOptions options,
                           Modifier modifier) {
  auto& c = static_cast<Composer&>(*this);
  c.observeTimer(timer);
  const auto s = timer.snapshot();
  c.Card(modifier, CardDefaults::filled(), [&] {
    c.Column(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
      TimerText(timer, options.format, Modifier().key("time"),
                options.textStyle);
      if (options.showProgress && s.mode == TimerMode::Countdown)
        TimerProgress(timer, Modifier().fillMaxWidth().key("progress"),
                      options.progressVariant);
      if (options.showControls)
        TimerControls(timer, Modifier().gap(spacing::sm).key("controls"));
    });
  });
}

}  // namespace simpleutils::gui::compose
