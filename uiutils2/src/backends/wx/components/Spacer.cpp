#include "Spacer.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class SpacerControl final : public Canvas {
 public:
  explicit SpacerControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &SpacerControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme&,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    background_ =
        node.modifier.backgroundColor.empty()
            ? inheritedBackground
            : parseColor(node.modifier.backgroundColor, inheritedBackground);
    addWindowConstraint(this, node.modifier);
    Refresh();
  }

  wxSize DoGetBestSize() const override { return wxSize(0, 0); }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    if (!size.x || !size.y)
      return;
    dc.SetBackground(wxBrush(background_));
    dc.Clear();
  }

  wxColour background_ = *wxWHITE;
};

}  // namespace

std::unique_ptr<Element> createSpacerElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<SpacerControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
