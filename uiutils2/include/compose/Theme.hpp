#pragma once
#include <array>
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

/// Semantic variants used by buttons, alerts, badges and progress bars.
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

struct ST_COMPOSE_API VariantPalette {
  Color base;
  Color hover;
  Color active;
  Color contrast;
  Color subtleBackground;
  Color subtleBorder;
  Color subtleText;
  Color border;
  // Optional text color for outline buttons on the theme surface.
  Color outlineText;
  bool operator==(const VariantPalette& other) const noexcept;
  bool operator!=(const VariantPalette& other) const noexcept {
    return !(*this == other);
  }
};

/// Toolkit-independent, copyable design tokens. All presets use this same
/// type, and individual Modifier overrides retain precedence.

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

  // Additional component tokens. Empty optional colors inherit from the
  // main surface or the semantic palette.
  std::string name = "Bootstrap 5";
  bool dark = false;
  Color codeText{"#d63384"};
  Color selectionBackground;
  Color selectionText;
  Color progressTrack;
  Color cardShadow{"#000000"};
  int cardPadding = 16;
  int cardBorderWidth = 1;
  int alertPaddingX = 16;
  int alertPaddingY = 12;
  int badgeRadius = -1;  // -1: pill
  int badgePaddingX = 9;
  int badgePaddingY = 4;
  int checkboxSize = 18;
  int tableHeaderHeight = 38;
  int tableRowHeight = 36;
  int tabMinWidth = 64;
  int tabPaddingX = 14;
  int progressHeight = 16;
  int progressRadius = -1;  // -1: pill
  int textAreaHeight = 110;
  int buttonPaddingSmallX = 10;
  int buttonPaddingLargeX = 18;

  // Image framing never changes the original image's colors.
  Color imageBackground;             // empty: inherit container background
  Color imagePlaceholderBackground;  // empty: surfaceAlt
  Color imagePlaceholderText;        // empty: mutedText
  Color imageBorderColor;            // empty: border
  int imageRadius = 0;
  int imageBorderWidth = 0;

  // Empty entries fall back to the original Bootstrap palette.
  std::array<VariantPalette, 8> variants{};

  static Theme bootstrap();
  /// Start with a complete light/dark palette, then override any token.
  static Theme custom(std::string name, bool dark = false);
  /// Set all states explicitly, or generate coherent states from one accent.
  Theme& setPalette(Variant variant, VariantPalette colors);
  Theme& setAccent(Variant variant, Color base);
  /// Contrast ratio for hex RGB colors. Invalid colors throw invalid_argument.
  static double contrastRatio(const Color& first, const Color& second);
  bool operator==(const Theme& other) const noexcept;
  bool operator!=(const Theme& other) const noexcept {
    return !(*this == other);
  }

  VariantPalette palette(Variant variant) const;
};

}  // namespace simpleutils::gui::compose
