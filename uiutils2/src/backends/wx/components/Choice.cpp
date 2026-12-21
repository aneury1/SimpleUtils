#include "Choice.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class ChoiceControl final : public Canvas {
 public:
  bool AcceptsFocus() const override { return enabled_; }
  explicit ChoiceControl(wxWindow* parent) : Canvas(parent) {
    SetCursor(wxCursor(wxCURSOR_HAND));
    Bind(wxEVT_PAINT, &ChoiceControl::OnPaint, this);
    Bind(wxEVT_LEFT_DOWN, &ChoiceControl::OnLeftDown, this);
    Bind(wxEVT_ENTER_WINDOW, &ChoiceControl::OnEnter, this);
    Bind(wxEVT_LEAVE_WINDOW, &ChoiceControl::OnLeave, this);
    Bind(wxEVT_KEY_DOWN, &ChoiceControl::OnKeyDown, this);
    Bind(wxEVT_SET_FOCUS, &ChoiceControl::OnFocus, this);
    Bind(wxEVT_KILL_FOCUS, &ChoiceControl::OnBlur, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    const bool wasEnabled = enabled_;
    enabled_ = enabled;
    if (!enabled_)
      hover_ = false;
    if (wasEnabled != enabled_)
      SetCursor(wxCursor(enabled_ ? wxCURSOR_HAND : wxCURSOR_ARROW));
    options_.clear();
    options_.reserve(node.options.size());
    for (const std::string& option : node.options)
      options_.push_back(toWx(option));
    selected_ = node.selected;
    callback_ = node.onSelectionChange;
    outer_ = inheritedBackground;
    const VariantColors colors = variantColors(theme, Variant::Primary);
    fill_ = parseColor(theme.inputBackground.hex(), *wxWHITE);
    if (!node.modifier.backgroundColor.empty())
      fill_ = parseColor(node.modifier.backgroundColor, fill_);
    if (!enabled_)
      fill_ = parseColor(theme.disabledBackground.hex(), fill_);
    outerBorder_ = parseColor(theme.inputBorder.hex(), *wxBLACK);
    if (!node.modifier.borderColor.empty())
      outerBorder_ = parseColor(node.modifier.borderColor, outerBorder_);
    focusBorder_ = colors.base;
    if (!enabled_)
      outerBorder_ = parseColor(theme.disabledBorder.hex(), outerBorder_);
    focusRing_ = parseColor(theme.focusRing.hex(), colors.base);
    textColor_ = parseColor(theme.bodyText.hex(), *wxBLACK);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
    if (!enabled_)
      textColor_ = parseColor(theme.disabledText.hex(), textColor_);
    chevron_ = parseColor(theme.mutedText.hex(), textColor_);
    radius_ =
        node.modifier.radiusPx >= 0 ? node.modifier.radiusPx : theme.radius;
    borderWidth_ =
        node.modifier.borderWidthPx >= 0 ? node.modifier.borderWidthPx : 1;
    controlHeight_ = theme.controlHeight;
    font_ = makeFont(theme.fontBody, false);
    padding_ = node.modifier.paddingValue;
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    if (!options_.empty())
      SetName(options_[static_cast<std::size_t>(std::max(
          0, std::min(selected_, static_cast<int>(options_.size()) - 1)))]);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    TextShaper shaper(font_);
    int maxWidth = 180;
    for (const wxString& option : options_)
      maxWidth = std::max(maxWidth, shaper.measure(option).x + 24);
    return wxSize(maxWidth + 36 + padding_.left + padding_.right,
                  controlHeight_ + 4 + padding_.top + padding_.bottom);
  }

 private:
  void openMenu() {
    if (!enabled_ || options_.empty() || menuActive_)
      return;
    menuActive_ = true;
    auto* menu = new wxMenu();
    for (std::size_t i = 0; i < options_.size(); ++i) {
      const int id = menu->AppendRadioItem(wxID_ANY, options_[i])->GetId();
      menu->Bind(
          wxEVT_MENU,
          [this, i](wxCommandEvent&) { commitSelection(static_cast<int>(i)); },
          id);
      if (static_cast<int>(i) == selected_)
        menu->Check(id, true);
    }
    PopupMenu(menu);
    delete menu;
    menuActive_ = false;
  }

  void commitSelection(int next) {
    selected_ = next;
    Refresh();
    auto callback = callback_;
    if (callback)
      callback(next);
  }

  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetPen(wxPen(outerBorder_, 1));
      dc.SetBrush(wxBrush(fill_));
      dc.DrawRoundedRectangle(2, 2, size.x - 4, size.y - 4, radius_);
      dc.SetFont(font_);
      dc.SetTextForeground(textColor_);
      const wxString text =
          selected_ >= 0 && selected_ < static_cast<int>(options_.size())
              ? options_[static_cast<std::size_t>(selected_)]
              : wxString();
      dc.DrawText(text, 2 + padding_.left + 12,
                  (size.y - dc.GetTextExtent(text).y) / 2);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    if (focused_ && enabled_) {
      const wxColour halo = mixColor(focusRing_, outer_, 0.35);
      fillRounded(*gc, 0.0, 0.0, size.x, size.y, radius_ + 2.0, halo, false,
                  halo, 0.0);
    }
    const double x = 2.0;
    const double y = 2.0;
    const double w = std::max(0.0, size.x - 4.0);
    const double h = std::max(0.0, size.y - 4.0);
    const wxColour border = focused_ ? focusBorder_ : outerBorder_;
    fillRounded(*gc, x, y, w, h, radius_, fill_, borderWidth_ > 0, border,
                borderWidth_);
    const wxString text =
        selected_ >= 0 && selected_ < static_cast<int>(options_.size())
            ? options_[static_cast<std::size_t>(selected_)]
            : wxString();
    gc->SetFont(font_, textColor_);
    double tw = 0.0;
    double th = 0.0;
    gc->GetTextExtent(text, &tw, &th);
    gc->DrawText(text, x + padding_.left + 12.0, (size.y - th) / 2.0);

    const double cx = size.x - padding_.right - 18.0;
    const double cy = size.y / 2.0;
    wxPoint2DDouble points[3];
    points[0] = wxPoint2DDouble(cx - 4.0, cy - 2.0);
    points[1] = wxPoint2DDouble(cx, cy + 2.0);
    points[2] = wxPoint2DDouble(cx + 4.0, cy - 2.0);
    gc->SetPen(wxPen(chevron_, 2));
    gc->StrokeLines(3, points);
  }

  void OnLeftDown(wxMouseEvent& event) {
    if (!enabled_ || event.GetButton() != wxMOUSE_BTN_LEFT) {
      event.Skip();
      return;
    }
    SetFocus();
    openMenu();
  }
  void OnEnter(wxMouseEvent& event) {
    event.Skip();
    hover_ = true;
    Refresh();
  }
  void OnLeave(wxMouseEvent& event) {
    event.Skip();
    hover_ = false;
    Refresh();
  }
  void OnKeyDown(wxKeyEvent& event) {
    const int key = event.GetKeyCode();
    if (key == WXK_SPACE || key == WXK_RETURN || key == WXK_NUMPAD_ENTER ||
        (key == WXK_DOWN && event.AltDown())) {
      if (enabled_)
        openMenu();
      return;
    }
    if ((key == WXK_DOWN || key == WXK_UP) && enabled_ && !options_.empty()) {
      int next = selected_;
      if (next < 0)
        next = key == WXK_DOWN ? 0 : static_cast<int>(options_.size()) - 1;
      else
        next = std::max(0, std::min(static_cast<int>(options_.size()) - 1,
                                    next + (key == WXK_DOWN ? 1 : -1)));
      if (next != selected_)
        commitSelection(next);
      return;
    }
    event.Skip();
  }
  void OnFocus(wxFocusEvent& event) {
    event.Skip();
    focused_ = true;
    Refresh();
  }
  void OnBlur(wxFocusEvent& event) {
    event.Skip();
    focused_ = false;
    Refresh();
  }

  std::vector<wxString> options_;
  std::function<void(int)> callback_;
  wxFont font_;
  wxColour outer_ = *wxWHITE;
  wxColour fill_ = *wxWHITE;
  wxColour outerBorder_ = *wxBLACK;
  wxColour focusBorder_ = *wxBLUE;
  wxColour focusRing_ = *wxBLUE;
  wxColour textColor_ = *wxBLACK;
  wxColour chevron_ = *wxBLACK;
  int selected_ = -1;
  int radius_ = 6;
  int borderWidth_ = 1;
  int controlHeight_ = 38;
  EdgeInsets padding_{};
  bool hover_ = false;
  bool focused_ = false;
  bool menuActive_ = false;
};

}  // namespace

std::unique_ptr<Element> createChoiceElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<ChoiceControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
