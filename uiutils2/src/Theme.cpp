#include <algorithm>
#include <cmath>
#include <compose/Theme.hpp>
#include <stdexcept>
#include <tuple>

namespace simpleutils::gui::compose {

Theme Theme::bootstrap() {
  return Theme{};
}

VariantPalette Theme::palette(Variant variant) const {
  const auto index = static_cast<std::size_t>(variant);
  if (index >= variants.size())
    throw std::invalid_argument("Invalid theme variant");
  if (!variants[index].base.empty())
    return variants[index];
  VariantPalette result;
  switch (variant) {
    case Variant::Primary:
      result = {Color{"#0d6efd"}, Color{"#0b5ed7"}, Color{"#0a58ca"},
                Color{"#ffffff"}, Color{"#cfe2ff"}, Color{"#b6d4fe"},
                Color{"#084298"}, Color{"#0d6efd"}, {}};
      break;
    case Variant::Secondary:
      result = {Color{"#6c757d"}, Color{"#5c636a"}, Color{"#565e64"},
                Color{"#ffffff"}, Color{"#e2e3e5"}, Color{"#d3d6d8"},
                Color{"#41464b"}, Color{"#6c757d"}, {}};
      break;
    case Variant::Success:
      result = {Color{"#198754"}, Color{"#157347"}, Color{"#146c43"},
                Color{"#ffffff"}, Color{"#d1e7dd"}, Color{"#badbcc"},
                Color{"#0f5132"}, Color{"#198754"}, {}};
      break;
    case Variant::Danger:
      result = {Color{"#dc3545"}, Color{"#bb2d3b"}, Color{"#b02a37"},
                Color{"#ffffff"}, Color{"#f8d7da"}, Color{"#f5c2c7"},
                Color{"#842029"}, Color{"#dc3545"}, {}};
      break;
    case Variant::Warning:
      result = {Color{"#ffc107"}, Color{"#ffca2c"}, Color{"#ffcd39"},
                Color{"#000000"}, Color{"#fff3cd"}, Color{"#ffecb5"},
                Color{"#664d03"}, Color{"#ffc107"}, {}};
      break;
    case Variant::Info:
      result = {Color{"#0dcaf0"}, Color{"#31d2f2"}, Color{"#3dd5f3"},
                Color{"#000000"}, Color{"#cff4fc"}, Color{"#b6effb"},
                Color{"#055160"}, Color{"#0dcaf0"}, {}};
      break;
    case Variant::Light:
      result = {Color{"#f8f9fa"}, Color{"#f9fafb"}, Color{"#f8f9fa"},
                Color{"#000000"}, Color{"#fcfcfd"}, Color{"#fdfdfe"},
                Color{"#636464"}, Color{"#f8f9fa"}, {}};
      break;
    case Variant::Dark:
      result = {Color{"#212529"}, Color{"#1c1f23"}, Color{"#1a1d20"},
                Color{"#ffffff"}, Color{"#d3d3d4"}, Color{"#bcbebf"},
                Color{"#141619"}, Color{"#212529"}, {}};
      break;
  }
  return result;
}

namespace {
using RGB = std::array<int, 3>;
RGB rgb(const Color& color) {
  std::string value = color.hex();
  if (!value.empty() && value.front() == '#')
    value.erase(0, 1);
  if (value.size() == 3)
    value = {value[0], value[0], value[1], value[1], value[2], value[2]};
  if (value.size() != 6)
    throw std::invalid_argument("Theme color must be a hex RGB value");
  auto digit = [](char c) {
    if (c >= '0' && c <= '9')
      return c - '0';
    if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
      return c - 'A' + 10;
    throw std::invalid_argument("Invalid hex theme color");
  };
  return {digit(value[0]) * 16 + digit(value[1]),
          digit(value[2]) * 16 + digit(value[3]),
          digit(value[4]) * 16 + digit(value[5])};
}
Color hex(const RGB& value) {
  const char* digits = "0123456789abcdef";
  std::string result = "#";
  for (int c : value) {
    result += digits[c / 16];
    result += digits[c % 16];
  }
  return result;
}
Color mix(const Color& first, const Color& second, double fraction) {
  auto a = rgb(first);
  const auto b = rgb(second);
  for (std::size_t i = 0; i < a.size(); ++i)
    a[i] = static_cast<int>(
        std::lround(a[i] * (1.0 - fraction) + b[i] * fraction));
  return hex(a);
}
double luminance(const Color& color) {
  const auto channels = rgb(color);
  auto linear = [](int v) {
    const double x = v / 255.0;
    return x <= 0.04045 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4);
  };
  return 0.2126 * linear(channels[0]) + 0.7152 * linear(channels[1]) +
         0.0722 * linear(channels[2]);
}
Color readable(const Color& background, const Color& preferred) {
  if (Theme::contrastRatio(background, preferred) >= 4.5)
    return preferred;
  const Color black{"#000000"}, white{"#ffffff"};
  const Color target = Theme::contrastRatio(background, black) >=
                               Theme::contrastRatio(background, white)
                           ? black
                           : white;
  for (int i = 1; i <= 20; ++i) {
    const Color candidate = mix(preferred, target, i / 20.0);
    if (Theme::contrastRatio(background, candidate) >= 4.5)
      return candidate;
  }
  return target;
}
}  // namespace

double Theme::contrastRatio(const Color& first, const Color& second) {
  const double a = luminance(first), b = luminance(second);
  return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

Theme& Theme::setPalette(Variant variant, VariantPalette colors) {
  const auto index = static_cast<std::size_t>(variant);
  if (index >= variants.size())
    throw std::invalid_argument("Invalid theme variant");
  for (const Color* color :
       {&colors.base, &colors.hover, &colors.active, &colors.contrast,
        &colors.subtleBackground, &colors.subtleBorder, &colors.subtleText,
        &colors.border})
    (void)rgb(*color);
  if (!colors.outlineText.empty())
    (void)rgb(colors.outlineText);
  variants[index] = std::move(colors);
  return *this;
}

Theme& Theme::setAccent(Variant variant, Color base) {
  const Color black{"#000000"}, white{"#ffffff"};
  Color contrast =
      contrastRatio(base, white) >= contrastRatio(base, black) ? white : black;
  const Color shift = contrast == white ? black : white;
  const Color subtle = mix(surface, base, dark ? 0.23 : 0.13);
  return setPalette(
      variant, {base, mix(base, shift, 0.10), mix(base, shift, 0.20), contrast,
                subtle, mix(surface, base, 0.35), readable(subtle, base), base,
                readable(surface, base)});
}

Theme Theme::custom(std::string themeName, bool isDark) {
  Theme t;
  t.name = std::move(themeName);
  t.dark = isDark;
  if (isDark) {
    t.bodyBackground = "#15191f";
    t.surface = "#20262e";
    t.surfaceAlt = "#2b3440";
    t.bodyText = "#f0f3f7";
    t.mutedText = "#a9b5c5";
    t.border = "#465360";
    t.focusRing = "#91c5ff";
    t.inputBackground = "#151c24";
    t.inputBorder = "#59697b";
    t.disabledBackground = "#303842";
    t.disabledBorder = "#465360";
    t.disabledText = "#8b99a9";
    t.codeText = "#f6a8cc";
  }
  const std::array<Color, 8> accents =
      isDark ? std::array<Color, 8>{"#79b8ff", "#a3b2c7", "#6bd6a0", "#ff8b91",
                                    "#ffd166", "#76d9ed", "#e6edf5", "#3b4658"}
             : std::array<Color, 8>{"#2463d8", "#667085", "#16805b", "#bc3347",
                                    "#b87910", "#087f99", "#e5eaf0", "#293444"};
  for (std::size_t i = 0; i < accents.size(); ++i)
    t.setAccent(static_cast<Variant>(i), accents[i]);
  return t;
}

bool VariantPalette::operator==(const VariantPalette& o) const noexcept {
  return std::tie(base, hover, active, contrast, subtleBackground, subtleBorder,
                  subtleText, border, outlineText) ==
         std::tie(o.base, o.hover, o.active, o.contrast, o.subtleBackground,
                  o.subtleBorder, o.subtleText, o.border, o.outlineText);
}

bool Theme::operator==(const Theme& o) const noexcept {
  return std::tie(bodyBackground, surface, surfaceAlt, bodyText, mutedText,
                  border, focusRing, inputBackground, inputBorder,
                  disabledBackground, disabledBorder, disabledText, fontFamily,
                  radius, radiusSmall, radiusLarge, fontBody, lineHeight,
                  fontSmall, fontLarge, fontH1, fontH2, fontH3, fontH4, fontH5,
                  fontH6, controlHeightSmall, controlHeight, controlHeightLarge,
                  buttonPaddingX, buttonPaddingY, inputPaddingX, name, dark,
                  codeText, selectionBackground, selectionText, progressTrack,
                  cardShadow, cardPadding, cardBorderWidth, alertPaddingX,
                  alertPaddingY, badgeRadius, badgePaddingX, badgePaddingY,
                  checkboxSize, tableHeaderHeight, tableRowHeight, tabMinWidth,
                  tabPaddingX, progressHeight, progressRadius, textAreaHeight,
                  buttonPaddingSmallX, buttonPaddingLargeX, imageBackground,
                  imagePlaceholderBackground, imagePlaceholderText,
                  imageBorderColor, imageRadius, imageBorderWidth, variants) ==
         std::tie(
             o.bodyBackground, o.surface, o.surfaceAlt, o.bodyText, o.mutedText,
             o.border, o.focusRing, o.inputBackground, o.inputBorder,
             o.disabledBackground, o.disabledBorder, o.disabledText,
             o.fontFamily, o.radius, o.radiusSmall, o.radiusLarge, o.fontBody,
             o.lineHeight, o.fontSmall, o.fontLarge, o.fontH1, o.fontH2,
             o.fontH3, o.fontH4, o.fontH5, o.fontH6, o.controlHeightSmall,
             o.controlHeight, o.controlHeightLarge, o.buttonPaddingX,
             o.buttonPaddingY, o.inputPaddingX, o.name, o.dark, o.codeText,
             o.selectionBackground, o.selectionText, o.progressTrack,
             o.cardShadow, o.cardPadding, o.cardBorderWidth, o.alertPaddingX,
             o.alertPaddingY, o.badgeRadius, o.badgePaddingX, o.badgePaddingY,
             o.checkboxSize, o.tableHeaderHeight, o.tableRowHeight,
             o.tabMinWidth, o.tabPaddingX, o.progressHeight, o.progressRadius,
             o.textAreaHeight, o.buttonPaddingSmallX, o.buttonPaddingLargeX,
             o.imageBackground, o.imagePlaceholderBackground,
             o.imagePlaceholderText, o.imageBorderColor, o.imageRadius,
             o.imageBorderWidth, o.variants);
}

}  // namespace simpleutils::gui::compose
