#pragma once
#include <compose/Export.hpp>
#include <string>
#include <utility>

namespace simpleutils::gui::compose {

/// Bootstrap-style spacing scale in device-independent pixels.
namespace spacing {
inline constexpr int none = 0;
inline constexpr int xs = 4;
inline constexpr int sm = 8;
inline constexpr int md = 16;
inline constexpr int lg = 24;
inline constexpr int xl = 48;
}  // namespace spacing

struct Color {
  std::string value;

  Color() = default;
  Color(const char* hex) : value(hex ? hex : "") {}
  Color(std::string hex) : value(std::move(hex)) {}

  bool empty() const noexcept { return value.empty(); }
  const std::string& hex() const noexcept { return value; }
  bool operator==(const Color& other) const noexcept {
    return value == other.value;
  }
  bool operator!=(const Color& other) const noexcept {
    return value != other.value;
  }
};

/// Bootstrap semantic variants used by buttons, alerts, badges and progress bars.
enum class Variant {
  Primary,
  Secondary,
  Success,
  Danger,
  Warning,
  Info,
  Light,
  Dark
};

enum class ButtonSize { Small, Medium, Large };

struct VariantPalette {
  Color base;
  Color hover;
  Color active;
  Color contrast;
  Color subtleBackground;
  Color subtleBorder;
  Color subtleText;
  Color border;
};

/// Design tokens for the Bootstrap-styled control set. The default palette
/// follows Bootstrap 5's css variables: primary #0d6efd, body text #212529,
/// border #dee2e6, radius .375rem and the 0/4/8/16/24/48px spacing scale.
struct ST_COMPOSE_API Theme {
  Color bodyBackground{"#ffffff"};
  Color surface{"#ffffff"};
  Color surfaceAlt{"#f8f9fa"};
  Color bodyText{"#212529"};
  Color mutedText{"#6c757d"};
  Color border{"#dee2e6"};
  Color focusRing{"#86b7fe"};
  Color inputBackground{"#ffffff"};
  Color inputBorder{"#ced4da"};
  Color disabledBackground{"#e9ecef"};
  Color disabledBorder{"#dee2e6"};
  Color disabledText{"#adb5bd"};

  /// Optional installed font family used for all rendered text.
  std::string fontFamily;

  int radius = 6;
  int radiusSmall = 4;
  int radiusLarge = 8;

  int fontBody = 10;
  double lineHeight = 1.5;
  int fontSmall = 9;
  int fontLarge = 12;
  int fontH1 = 24;
  int fontH2 = 20;
  int fontH3 = 16;
  int fontH4 = 14;
  int fontH5 = 12;
  int fontH6 = 11;

  int controlHeightSmall = 30;
  int controlHeight = 38;
  int controlHeightLarge = 46;
  int buttonPaddingX = 14;
  int buttonPaddingY = 8;
  int inputPaddingX = 10;

  static Theme bootstrap();

  VariantPalette palette(Variant variant) const;
};

}  // namespace simpleutils::gui::compose
