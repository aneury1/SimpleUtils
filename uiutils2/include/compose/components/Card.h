#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Visual treatment of a card. Legacy preserves the original Card appearance.
enum class CardVariant { Legacy, Filled, Elevated, Outlined };

/// Empty colors inherit the active theme. Content color supplies the default
/// body text color for descendants; explicit text modifiers still win.
struct CardColors {
  Color containerColor;
  Color contentColor;
  Color disabledContainerColor;
  Color disabledContentColor;
};

/// Elevations use the same pixel units as Modifier. A negative state value
/// inherits defaultElevation; the renderer reserves space for the largest
/// state so pressing or focusing a card does not move adjacent controls.
struct CardElevation {
  int defaultElevation = 0;
  int hoveredElevation = -1;
  int pressedElevation = -1;
  int focusedElevation = -1;
  int disabledElevation = 0;
};

struct CardBorder {
  int width = -1;  // -1 = variant default; 0 = no border
  Color color;
};

struct CardOptions {
  CardVariant variant = CardVariant::Legacy;
  int cornerRadius = -1;  // -1 = theme radiusLarge
  CardColors colors;
  CardElevation elevation;
  CardBorder border;
};

/// Theme-aware presets. Override individual options before calling Card().
struct CardDefaults {
  static CardOptions filled() {
    CardOptions options;
    options.variant = CardVariant::Filled;
    return options;
  }
  static CardOptions elevated() {
    CardOptions options;
    options.variant = CardVariant::Elevated;
    options.elevation = {2, 5, 1, 4, 0};
    return options;
  }
  static CardOptions outlined() {
    CardOptions options;
    options.variant = CardVariant::Outlined;
    return options;
  }
  static CardColors cardColors(Color container = {}, Color content = {},
                               Color disabledContainer = {},
                               Color disabledContent = {}) {
    return {std::move(container), std::move(content),
            std::move(disabledContainer), std::move(disabledContent)};
  }
  static CardElevation cardElevation(int normal = 0, int hovered = -1,
                                     int pressed = -1, int focused = -1,
                                     int disabled = 0) {
    return {normal, hovered, pressed, focused, disabled};
  }
};

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API CardComponent {
  friend class Composer;
  CardComponent() = default;

 protected:
  ~CardComponent() = default;

 public:
  void Card(const Modifier& modifier, const std::function<void()>& body);
  void Card(const std::function<void()>& body, Modifier modifier = {});
  /// Styled card with freely composed content and theme-based defaults.
  void Card(const Modifier& modifier, CardOptions options,
            const std::function<void()>& body);
  /// Interactive card; child buttons and input controls retain their events.
  void Card(const Modifier& modifier, CardOptions options,
            std::function<void()> onClick, const std::function<void()>& body);
};

}  // namespace simpleutils::gui::compose
