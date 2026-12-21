#include "IntegerField.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class NumberControl final : public wxSpinCtrl {
  std::function<void(int)> changed;

 public:
  explicit NumberControl(wxWindow* parent) : wxSpinCtrl(parent, wxID_ANY) {
    Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
      auto callback = changed;
      if (callback)
        callback(GetValue());
    });
  }
  void apply(const Node& n, const Theme& t, const wxColour&, bool enabled) {
    changed = {};
    SetRange(n.minimum, n.maximum);
    SetIncrement(n.step);
    if (GetValue() != n.selected)
      SetValue(n.selected);
    Enable(enabled);
    SetFont(makeFont(t.fontBody, false));
    SetForegroundColour(parseColor(
        enabled ? t.bodyText.hex() : t.disabledText.hex(), *wxBLACK));
    SetBackgroundColour(parseColor(
        enabled ? t.inputBackground.hex() : t.disabledBackground.hex(),
        *wxWHITE));
    if (!n.modifier.foregroundColor.empty() && enabled)
      SetForegroundColour(
          parseColor(n.modifier.foregroundColor, GetForegroundColour()));
    if (!n.modifier.backgroundColor.empty() && enabled)
      SetBackgroundColour(
          parseColor(n.modifier.backgroundColor, GetBackgroundColour()));
    addWindowConstraint(this, n.modifier);
    Refresh();
    changed = n.onSelectionChange;
  }
};

}  // namespace

std::unique_ptr<Element> createIntegerFieldElement(wxWindow* parent,
                                                   NodeKind kind) {
  return std::make_unique<LeafElement<NumberControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
