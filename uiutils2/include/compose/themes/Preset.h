#pragma once
#include <algorithm>
#include <compose/Theme.hpp>

namespace simpleutils::gui::compose::themes::detail {
inline void applyAccents(Theme& t, const std::array<Color, 8>& accents) {
  for (std::size_t i = 0; i < accents.size(); ++i)
    t.setAccent(static_cast<Variant>(i), accents[i]);
}
inline void applyShape(Theme& t, int radius, int height, int font,
                       int padding) {
  t.radius = radius;
  t.radiusSmall = radius / 2;
  t.radiusLarge = radius == 0 ? 0 : radius + 4;
  t.controlHeight = height;
  t.controlHeightSmall = height - 8;
  t.controlHeightLarge = height + 8;
  t.fontBody = font;
  t.fontSmall = font - 1;
  t.fontLarge = font + 2;
  t.fontH1 = font + 14;
  t.fontH2 = font + 10;
  t.fontH3 = font + 6;
  t.fontH4 = font + 4;
  t.fontH5 = font + 2;
  t.fontH6 = font + 1;
  t.cardPadding = padding;
  t.badgeRadius = radius;
  t.imageRadius = radius;
  t.imageBorderWidth = 1;
  t.alertPaddingX = padding;
  t.alertPaddingY = std::max(8, padding - 4);
  t.checkboxSize = std::max(16, height / 2);
  t.buttonPaddingX = std::max(10, padding - 2);
  t.buttonPaddingSmallX = std::max(8, t.buttonPaddingX - 4);
  t.buttonPaddingLargeX = t.buttonPaddingX + 4;
  t.tableHeaderHeight = height;
  t.tableRowHeight = height - 2;
  t.progressRadius = radius;
  t.progressHeight = std::max(8, height / 3);
}
}  // namespace simpleutils::gui::compose::themes::detail
