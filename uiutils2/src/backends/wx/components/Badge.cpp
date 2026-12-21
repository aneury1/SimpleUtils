#include "Badge.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class BadgeControl final : public Canvas {
 public:
  explicit BadgeControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &BadgeControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    text_ = toWx(node.text);
    font_ = makeFont(theme.fontSmall, true);
    const VariantColors colors = variantColors(theme, node.variant);
    outer_ = inheritedBackground;
    background_ = enabled_
                      ? colors.base
                      : parseColor(theme.disabledBackground.hex(), colors.base);
    textColor_ = enabled_
                     ? colors.contrast
                     : parseColor(theme.disabledText.hex(), colors.contrast);
    if (!node.modifier.backgroundColor.empty())
      background_ = parseColor(node.modifier.backgroundColor, background_);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
    if (!enabled_) {
      background_ = parseColor(theme.disabledBackground.hex(), background_);
      textColor_ = parseColor(theme.disabledText.hex(), textColor_);
    }
    padding_ = node.modifier.paddingValue;
    radius_ = node.modifier.radiusPx >= 0 ? node.modifier.radiusPx
                                          : theme.badgeRadius;
    padX_ = theme.badgePaddingX;
    padY_ = theme.badgePaddingY;
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    SetName(text_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    TextShaper shaper(font_);
    const wxSize text = shaper.measure(text_);
    return wxSize(
        text.x + 2 * padX_ + padding_.left + padding_.right,
        std::max(22, text.y + 2 * padY_) + padding_.top + padding_.bottom);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetFont(font_);
      dc.SetTextForeground(textColor_);
      const wxSize text = dc.GetTextExtent(text_);
      dc.DrawText(text_, padding_.left + padX_, (size.y - text.y) / 2);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    const double x = padding_.left;
    const double y = padding_.top;
    const double w = size.x - padding_.left - padding_.right;
    const double h = size.y - padding_.top - padding_.bottom;
    fillRounded(*gc, x, y, w, h, radius_ < 0 ? h / 2.0 : radius_, background_,
                false, background_, 0.0);
    drawCenteredText(*gc, text_, font_, textColor_, x, y, w, h);
  }

  wxString text_;
  wxFont font_;
  wxColour outer_ = *wxWHITE;
  wxColour background_ = *wxBLACK;
  wxColour textColor_ = *wxWHITE;
  EdgeInsets padding_{};
  int radius_ = -1, padX_ = 9, padY_ = 4;
};

}  // namespace

std::unique_ptr<Element> createBadgeElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<BadgeControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
