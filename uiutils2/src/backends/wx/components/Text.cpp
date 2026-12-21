#include "Text.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class LabelControl final : public Canvas {
 public:
  explicit LabelControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &LabelControl::OnPaint, this);
    Bind(wxEVT_SIZE, &LabelControl::OnSize, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    rawText_ = toWx(node.text);
    style_ = node.textStyle;
    padding_ = node.modifier.paddingValue;
    minWidthFloor_ = node.modifier.minWidthPx;
    minHeightFloor_ = node.modifier.minHeightPx;
    fixedWidth_ = node.modifier.widthPx;
    fixedHeight_ = node.modifier.heightPx;
    font_ = styleFont(theme, style_);
    lineHeight_ = theme.lineHeight;
    wxColour color = colorForStyle(theme, style_);
    if (!node.modifier.foregroundColor.empty())
      color = parseColor(node.modifier.foregroundColor, color);
    if (!enabled_)
      color = parseColor(theme.disabledText.hex(), color);
    color_ = color;
    background_ =
        node.modifier.backgroundColor.empty()
            ? inheritedBackground
            : parseColor(node.modifier.backgroundColor, inheritedBackground);
    // A newly created control can be only a few pixels wide before layout.
    // Preserve the intrinsic width when a row measures its unweighted labels.
    naturalWidth_ = TextShaper(font_).layout(node.text, 0).width;
    wrapWidth_ = -1;
    relayout();
    updateBounds();
    SetName(rawText_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(naturalWidth_ + padding_.left + padding_.right,
                  block_.height + padding_.top + padding_.bottom);
  }

 private:
  int naturalWidth_ = 0;
  double lineHeight_ = 1.5;
  void relayout() {
    int contentWidth = 0;
    if (fixedWidth_ > 0) {
      contentWidth = std::max(1, fixedWidth_ - padding_.left - padding_.right);
    } else if (wrapWidth_ > 0) {
      contentWidth = wrapWidth_;
    } else if (GetClientSize().x > 0 && IsShownOnScreen()) {
      contentWidth =
          std::max(1, GetClientSize().x - padding_.left - padding_.right);
    }
    wrapWidth_ = contentWidth;
    TextShaper shaper(font_);
    block_ = shaper.layout(fromWx(rawText_), contentWidth, lineHeight_);
  }

  void updateBounds() {
    const int bestWidth = block_.width + padding_.left + padding_.right;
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
    (void)bestWidth;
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
      dc.SetBackground(wxBrush(background_));
      dc.Clear();
      dc.SetFont(font_);
      dc.SetTextForeground(color_);
      for (std::size_t i = 0; i < block_.lines.size(); ++i)
        dc.DrawText(block_.lines[i], padding_.left,
                    padding_.top + static_cast<int>(i) * block_.lineHeight);
      return;
    }
    fillRect(*gc, size.x, size.y, background_);
    drawBlock(*gc, block_, font_, color_, padding_.left, padding_.top);
  }

  wxString rawText_;
  TextStyle style_ = TextStyle::Body;
  wxFont font_;
  wxColour color_ = *wxBLACK;
  wxColour background_ = *wxWHITE;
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

std::unique_ptr<Element> createTextElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<LabelControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
