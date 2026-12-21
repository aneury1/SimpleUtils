#include "Alert.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class AlertControl final : public Canvas {
 public:
  explicit AlertControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &AlertControl::OnPaint, this);
    Bind(wxEVT_SIZE, &AlertControl::OnSize, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    rawText_ = toWx(node.text);
    const VariantColors colors = variantColors(theme, node.variant);
    outer_ = inheritedBackground;
    background_ = colors.subtleBackground;
    border_ = colors.subtleBorder;
    textColor_ = enabled_
                     ? colors.subtleText
                     : parseColor(theme.disabledText.hex(), colors.subtleText);
    if (!node.modifier.backgroundColor.empty())
      background_ = parseColor(node.modifier.backgroundColor, background_);
    if (!node.modifier.borderColor.empty())
      border_ = parseColor(node.modifier.borderColor, border_);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
    if (!enabled_)
      textColor_ = parseColor(theme.disabledText.hex(), textColor_);
    borderWidth_ =
        node.modifier.borderWidthPx >= 0 ? node.modifier.borderWidthPx : 1;
    radius_ =
        node.modifier.radiusPx >= 0 ? node.modifier.radiusPx : theme.radius;
    font_ = makeFont(theme.fontBody, false);
    padding_ = node.modifier.hasPadding
                   ? node.modifier.paddingValue
                   : EdgeInsets{theme.alertPaddingY, theme.alertPaddingX,
                                theme.alertPaddingY, theme.alertPaddingX};
    minWidthFloor_ = node.modifier.minWidthPx;
    minHeightFloor_ = node.modifier.minHeightPx;
    fixedWidth_ = node.modifier.widthPx;
    fixedHeight_ = node.modifier.heightPx;
    wrapWidth_ = -1;
    relayout();
    updateBounds();
    SetName(rawText_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(block_.width + padding_.left + padding_.right,
                  block_.height + padding_.top + padding_.bottom);
  }

 private:
  void relayout() {
    int contentWidth = 0;
    if (fixedWidth_ > 0) {
      contentWidth = std::max(1, fixedWidth_ - padding_.left - padding_.right);
    } else if (wrapWidth_ > 0) {
      contentWidth = wrapWidth_;
    } else if (GetClientSize().x > 0) {
      contentWidth =
          std::max(1, GetClientSize().x - padding_.left - padding_.right);
    }
    wrapWidth_ = contentWidth;
    TextShaper shaper(font_);
    block_ = shaper.layout(fromWx(rawText_), contentWidth);
  }

  void updateBounds() {
    const int bestHeight = block_.height + padding_.top + padding_.bottom;
    const int minW = fixedWidth_ > 0 ? fixedWidth_ : minWidthFloor_;
    const int minH =
        fixedHeight_ > 0 ? fixedHeight_ : std::max(minHeightFloor_, bestHeight);
    SetMinSize(wxSize(minW > 0 ? minW : -1, minH > 0 ? minH : -1));
    if (fixedWidth_ > 0 || fixedHeight_ > 0)
      SetMaxSize(wxSize(fixedWidth_ > 0 ? fixedWidth_ : -1,
                        fixedHeight_ > 0 ? fixedHeight_ : -1));
    else
      SetMaxSize(wxDefaultSize);
    InvalidateBestSize();
  }

  void OnSize(wxSizeEvent& event) {
    event.Skip();
    if (adjusting_)
      return;
    int available = fixedWidth_ > 0 ? fixedWidth_ : GetClientSize().x;
    if (available <= 0)
      return;
    const int contentWidth =
        std::max(1, available - padding_.left - padding_.right);
    if (contentWidth == wrapWidth_)
      return;
    wrapWidth_ = contentWidth;
    relayout();
    updateBounds();
    if (wxWindow* parent = GetParent()) {
      adjusting_ = true;
      parent->Layout();
      adjusting_ = false;
    }
  }

  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetFont(font_);
      dc.SetTextForeground(textColor_);
      for (std::size_t i = 0; i < block_.lines.size(); ++i)
        dc.DrawText(block_.lines[i], padding_.left,
                    padding_.top + static_cast<int>(i) * block_.lineHeight);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    fillRounded(*gc, 0.0, 0.0, size.x, size.y, radius_, background_,
                borderWidth_ > 0, border_, borderWidth_);
    drawBlock(*gc, block_, font_, textColor_, padding_.left, padding_.top);
  }

  wxString rawText_;
  wxFont font_;
  wxColour outer_ = *wxWHITE;
  wxColour background_ = *wxWHITE;
  wxColour border_ = *wxBLACK;
  wxColour textColor_ = *wxBLACK;
  int borderWidth_ = 1;
  int radius_ = 6;
  TextBlock block_;
  EdgeInsets padding_{};
  int minWidthFloor_ = 0;
  int minHeightFloor_ = 0;
  int fixedWidth_ = 0;
  int fixedHeight_ = 0;
  int wrapWidth_ = -1;
  bool adjusting_ = false;
};

}  // namespace

std::unique_ptr<Element> createAlertElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<AlertControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
