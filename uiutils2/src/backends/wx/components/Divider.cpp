#include "Divider.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class DividerControl final : public Canvas {
 public:
  explicit DividerControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &DividerControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    outer_ = inheritedBackground;
    line_ = parseColor(theme.border.hex(), *wxBLACK);
    if (!node.modifier.backgroundColor.empty())
      line_ = parseColor(node.modifier.backgroundColor, line_);
    if (!node.modifier.borderColor.empty())
      line_ = parseColor(node.modifier.borderColor, line_);
    padding_ = node.modifier.paddingValue;
    addWindowConstraint(this, node.modifier);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(std::max(1, padding_.left + padding_.right),
                  std::max(1, padding_.top + padding_.bottom + 1));
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetPen(wxPen(line_, 1));
      const int y = size.y / 2;
      dc.DrawLine(padding_.left, y, size.x - padding_.right, y);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    gc->SetPen(wxPen(line_, 1));
    const double y = std::max(0, size.y / 2) + 0.5;
    gc->StrokeLine(static_cast<double>(padding_.left), y,
                   static_cast<double>(size.x - padding_.right), y);
  }

  wxColour outer_ = *wxWHITE;
  wxColour line_ = *wxBLACK;
  EdgeInsets padding_{};
};

}  // namespace

std::unique_ptr<Element> createDividerElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<DividerControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
