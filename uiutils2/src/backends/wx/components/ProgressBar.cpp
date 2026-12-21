#include "ProgressBar.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class ProgressControl final : public Canvas {
 public:
  explicit ProgressControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &ProgressControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    outer_ = inheritedBackground;
    track_ = parseColor(theme.progressTrack.hex(),
                        parseColor(theme.surfaceAlt.hex(), *wxLIGHT_GREY));
    height_ = theme.progressHeight;
    radius_ = node.modifier.radiusPx >= 0 ? node.modifier.radiusPx
                                          : theme.progressRadius;
    if (!node.modifier.backgroundColor.empty())
      track_ = parseColor(node.modifier.backgroundColor, track_);
    VariantColors colors = variantColors(theme, node.variant);
    fill_ = enabled_ ? colors.base
                     : parseColor(theme.disabledText.hex(), colors.base);
    if (!node.modifier.foregroundColor.empty())
      fill_ = parseColor(node.modifier.foregroundColor, fill_);
    maximum_ = std::max(1, node.progressMax);
    value_ = std::max(0, std::min(node.progress, maximum_));
    padding_ = node.modifier.paddingValue;
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(180 + padding_.left + padding_.right,
                  height_ + padding_.top + padding_.bottom);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    const double x = padding_.left;
    const double y = padding_.top;
    const double w = std::max(0, size.x - padding_.left - padding_.right);
    const double h = std::max(0, size.y - padding_.top - padding_.bottom);
    const double radius =
        radius_ < 0 ? h / 2.0 : std::min(h / 2.0, static_cast<double>(radius_));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetPen(*wxTRANSPARENT_PEN);
      dc.SetBrush(wxBrush(track_));
      dc.DrawRoundedRectangle(static_cast<int>(x), static_cast<int>(y),
                              static_cast<int>(w), static_cast<int>(h),
                              static_cast<int>(radius));
      const double ratio =
          static_cast<double>(value_) / static_cast<double>(maximum_);
      dc.SetBrush(wxBrush(fill_));
      dc.DrawRoundedRectangle(static_cast<int>(x), static_cast<int>(y),
                              static_cast<int>(w * ratio), static_cast<int>(h),
                              static_cast<int>(radius));
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    fillRounded(*gc, x, y, w, h, radius, track_, false, track_, 0.0);
    const double ratio =
        static_cast<double>(value_) / static_cast<double>(maximum_);
    const double progressWidth = w * ratio;
    if (progressWidth > 0.0)
      fillRounded(*gc, x, y, progressWidth, h,
                  std::min(radius, progressWidth / 2.0), fill_, false, fill_,
                  0.0);
  }

  wxColour outer_ = *wxWHITE;
  wxColour track_ = *wxLIGHT_GREY;
  wxColour fill_ = *wxBLUE;
  int value_ = 0;
  int height_ = 16, radius_ = -1;
  int maximum_ = 100;
  EdgeInsets padding_{};
};

}  // namespace

std::unique_ptr<Element> createProgressBarElement(wxWindow* parent,
                                                  NodeKind kind) {
  return std::make_unique<LeafElement<ProgressControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
