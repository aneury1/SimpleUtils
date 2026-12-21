#pragma once
#include <compose/Composition.h>
#include <compose/components/Alarm.h>
#include <compose/components/Alert.h>
#include <compose/components/AlertDialog.h>
#include <compose/components/Badge.h>
#include <compose/components/Button.h>
#include <compose/components/Canvas.h>
#include <compose/components/Card.h>
#include <compose/components/Checkbox.h>
#include <compose/components/Choice.h>
#include <compose/components/Clock.h>
#include <compose/components/Column.h>
#include <compose/components/Container.h>
#include <compose/components/Divider.h>
#include <compose/components/ElevatedCard.h>
#include <compose/components/Heading.h>
#include <compose/components/Image.h>
#include <compose/components/IntegerField.h>
#include <compose/components/MenuBar.h>
#include <compose/components/OutlineButton.h>
#include <compose/components/OutlinedCard.h>
#include <compose/components/ProgressBar.h>
#include <compose/components/Row.h>
#include <compose/components/Scroll.h>
#include <compose/components/Spacer.h>
#include <compose/components/Table.h>
#include <compose/components/Tabs.h>
#include <compose/components/Text.h>
#include <compose/components/TextArea.h>
#include <compose/components/TextField.h>
#include <compose/components/Timer.h>
#include <stdexcept>

namespace simpleutils::gui::compose {

/// Declarative facade. Component capabilities implement the original
/// compose.Text(), compose.Button(), compose.Card(), ... API.
class ST_COMPOSE_API Composer : public TextComponent,
                                public HeadingComponent,
                                public ColumnComponent,
                                public RowComponent,
                                public CardComponent,
                                public ElevatedCardComponent,
                                public OutlinedCardComponent,
                                public ContainerComponent,
                                public ScrollComponent,
                                public SpacerComponent,
                                public DividerComponent,
                                public ButtonComponent,
                                public OutlineButtonComponent,
                                public TextFieldComponent,
                                public TextAreaComponent,
                                public CheckboxComponent,
                                public IntegerFieldComponent,
                                public ChoiceComponent,
                                public BadgeComponent,
                                public AlertComponent,
                                public AlertDialogComponent,
                                public ProgressBarComponent,
                                public TableComponent,
                                public TabsComponent,
                                public ImageComponent,
                                public CanvasComponent,
                                public MenuBarComponent,
                                public TimerComponent,
                                public ClockComponent,
                                public AlarmComponent {
 public:
  void SetTheme(const Theme& theme);

  /// Remember a shared time-state handle in the current branch and register
  /// it with the event-loop driver, including when there is no visible widget.
  TimerState rememberTimer(const std::string& key, TimerOptions options = {});
  TimerState rememberStopwatch(const std::string& key,
                               Milliseconds refresh = Milliseconds{100});
  TimerState rememberCountdown(const std::string& key, Milliseconds duration,
                               Milliseconds refresh = Milliseconds{100});
  ClockState rememberClock(const std::string& key);
  AlarmState rememberAlarm(const std::string& key, AlarmOptions options = {});
  /// Bind externally created state to this composition's driver.
  void observeTimer(const TimerState& timer);
  void observeClock(const ClockState& clock);
  void observeAlarm(const AlarmState& alarm);

  /// Remember a state cell scoped to the current container path. The key must
  /// be non-empty and unique within the current composition branch.
  template <class T>
  State<T> remember(const std::string& key, T initial) {
    if (key.empty())
      throw std::invalid_argument(
          "Composer::remember requires a non-empty key.");
    const std::string full =
        paths_.back().empty() ? key : paths_.back() + "/" + key;
    if (!owner_.usedKeys_.insert(full).second)
      throw std::logic_error("Composer::remember: duplicate key '" + full +
                             "'.");
    auto base = owner_.rememberState(full, std::type_index(typeid(T)), [&] {
      return std::make_shared<StateCell<T>>(std::move(initial));
    });
    return State<T>(std::static_pointer_cast<StateCell<T>>(base));
  }

 private:
  friend class Composition;
  friend class TextComponent;
  friend class HeadingComponent;
  friend class ColumnComponent;
  friend class RowComponent;
  friend class CardComponent;
  friend class ElevatedCardComponent;
  friend class OutlinedCardComponent;
  friend class ContainerComponent;
  friend class ScrollComponent;
  friend class SpacerComponent;
  friend class DividerComponent;
  friend class ButtonComponent;
  friend class OutlineButtonComponent;
  friend class TextFieldComponent;
  friend class TextAreaComponent;
  friend class CheckboxComponent;
  friend class IntegerFieldComponent;
  friend class ChoiceComponent;
  friend class BadgeComponent;
  friend class AlertComponent;
  friend class AlertDialogComponent;
  friend class ProgressBarComponent;
  friend class TableComponent;
  friend class TabsComponent;
  friend class ImageComponent;
  friend class CanvasComponent;
  friend class MenuBarComponent;
  Composer(Composition& owner, Node& root);
  void addNode(Node node);
  void registerTickSource(detail::TickSourcePtr source);
  void pushContainer(NodeKind kind, const Modifier& modifier,
                     const std::function<void()>& body);

  Composition& owner_;
  std::vector<Node*> stack_;
  std::vector<std::string> paths_;
};

}  // namespace simpleutils::gui::compose
