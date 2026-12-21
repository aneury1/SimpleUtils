#include "Card.h"
#include "Container.h"

namespace simpleutils::gui::compose::wxbackend {

void resolveCardStyle(const Node& node, const Theme& theme,
                      const wxColour& inheritedBackground, bool enabled,
                      wxColour& fill, wxColour& border, int& borderWidth,
                      int& radius, EdgeInsets& padding, Theme& childTheme) {
  const CardOptions& options = node.cardOptions;
  const bool legacy = options.variant == CardVariant::Legacy;
  const bool outlined = legacy || options.variant == CardVariant::Outlined;
  const Color& defaultFill =
      options.variant == CardVariant::Filled ? theme.surfaceAlt : theme.surface;
  const Color& containerColor = options.colors.containerColor;
  fill = parseColor(
      containerColor.empty() ? defaultFill.hex() : containerColor.hex(),
      inheritedBackground);
  if (!node.modifier.backgroundColor.empty())
    fill = parseColor(node.modifier.backgroundColor, fill);

  border = parseColor(options.border.color.hex(), border);
  if (!node.modifier.borderColor.empty())
    border = parseColor(node.modifier.borderColor, border);
  borderWidth = options.border.width >= 0
                    ? options.border.width
                    : (outlined ? theme.cardBorderWidth : 0);
  if (node.modifier.borderWidthPx >= 0)
    borderWidth = node.modifier.borderWidthPx;
  radius = options.cornerRadius >= 0 ? options.cornerRadius : theme.radiusLarge;
  if (node.modifier.radiusPx >= 0)
    radius = node.modifier.radiusPx;

  if (!options.colors.contentColor.empty())
    childTheme.bodyText = options.colors.contentColor;
  if (!node.modifier.foregroundColor.empty())
    childTheme.bodyText = Color(node.modifier.foregroundColor);
  if (!enabled) {
    if (!options.colors.disabledContainerColor.empty())
      fill = parseColor(options.colors.disabledContainerColor.hex(), fill);
    else if (!legacy)
      fill = parseColor(theme.disabledBackground.hex(), fill);
    if (!options.colors.disabledContentColor.empty())
      childTheme.disabledText = options.colors.disabledContentColor;
    if (!legacy)
      border = parseColor(theme.disabledBorder.hex(), border);
  }
  if (!node.modifier.hasPadding)
    padding = EdgeInsets{theme.cardPadding, theme.cardPadding,
                         theme.cardPadding, theme.cardPadding};

  // Native child windows are rectangular. Keep them inside the
  // rounded surface rather than allowing them to cover its corners.
  if (!legacy || options.cornerRadius >= 0) {
    const int cornerInset =
        static_cast<int>(std::ceil(std::max(0, radius) * 0.30));
    padding.top = std::max(padding.top, cornerInset);
    padding.right = std::max(padding.right, cornerInset);
    padding.bottom = std::max(padding.bottom, cornerInset);
    padding.left = std::max(padding.left, cornerInset);
  }
}

std::unique_ptr<Element> createCardElement(wxWindow* parent, bool root,
                                           bool rootScroll) {
  return createContainerElement(parent, NodeKind::Card, root, rootScroll);
}

}  // namespace simpleutils::gui::compose::wxbackend
