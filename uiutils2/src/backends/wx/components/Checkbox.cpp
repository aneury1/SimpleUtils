#include "Checkbox.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class CheckboxControl final : public Canvas {
 public:
  bool AcceptsFocus() const override { return enabled_; }
  explicit CheckboxControl(wxWindow* parent) : Canvas(parent) {
    SetCursor(wxCursor(wxCURSOR_HAND));
    Bind(wxEVT_PAINT, &CheckboxControl::OnPaint, this);
    Bind(wxEVT_LEFT_DOWN, &CheckboxControl::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &CheckboxControl::OnLeftUp, this);
    Bind(wxEVT_ENTER_WINDOW, &CheckboxControl::OnEnter, this);
    Bind(wxEVT_LEAVE_WINDOW, &CheckboxControl::OnLeave, this);
    Bind(wxEVT_KEY_DOWN, &CheckboxControl::OnKeyDown, this);
    Bind(wxEVT_SET_FOCUS, &CheckboxControl::OnFocus, this);
    Bind(wxEVT_KILL_FOCUS, &CheckboxControl::OnBlur, this);
    Bind(wxEVT_MOUSE_CAPTURE_LOST, &CheckboxControl::OnCaptureLost, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    const bool wasEnabled = enabled_;
    enabled_ = enabled;
    if (!enabled_) {
      hover_ = false;
      pressed_ = false;
      if (HasCapture())
        ReleaseMouse();
    }
    if (wasEnabled != enabled_)
      SetCursor(wxCursor(enabled_ ? wxCURSOR_HAND : wxCURSOR_ARROW));
    checked_ = node.checked;
    text_ = toWx(node.text);
    callback_ = node.onCheckedChange;
    outer_ = inheritedBackground;
    const VariantColors colors = variantColors(theme, Variant::Primary);
    checkedColor_ = colors.base;
    textColor_ = parseColor(theme.bodyText.hex(), *wxBLACK);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
    if (!enabled_)
      textColor_ = parseColor(theme.disabledText.hex(), textColor_);
    inputBackground_ = parseColor(theme.inputBackground.hex(), *wxWHITE);
    inputBorder_ = parseColor(theme.inputBorder.hex(), *wxBLACK);
    disabledBackground_ = parseColor(theme.disabledBackground.hex(), outer_);
    disabledBorder_ = parseColor(theme.disabledBorder.hex(), outer_);
    boxSize_ = std::max(8, theme.checkboxSize);
    focusRing_ = parseColor(theme.focusRing.hex(), checkedColor_);
    contrast_ = colors.contrast;
    radius_ = node.modifier.radiusPx >= 0 ? node.modifier.radiusPx
                                          : theme.radiusSmall;
    font_ = makeFont(theme.fontBody, false);
    padding_ = node.modifier.paddingValue;
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    SetName(text_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    TextShaper shaper(font_);
    const wxSize text = shaper.measure(text_);
    const int pad = text_.empty() ? 0 : 10;
    return wxSize(
        boxSize_ + pad + text.x + padding_.left + padding_.right,
        std::max(boxSize_ + 6, text.y + 12) + padding_.top + padding_.bottom);
  }

 private:
  bool hitTest(const wxPoint& point) const {
    return wxRect(GetClientSize()).Contains(point);
  }

  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      const int boxY = (size.y - boxSize_) / 2;
      dc.SetPen(wxPen(checked_ ? checkedColor_ : inputBorder_, 1));
      dc.SetBrush(wxBrush(checked_ ? checkedColor_ : inputBackground_));
      dc.DrawRoundedRectangle(padding_.left + 1, boxY, boxSize_, boxSize_,
                              radius_);
      dc.SetFont(font_);
      dc.SetTextForeground(textColor_);
      const int textX = padding_.left + boxSize_ + (text_.empty() ? 0 : 10);
      dc.DrawText(text_, textX, (size.y - dc.GetTextExtent(text_).y) / 2);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    const double boxSize = boxSize_;
    const double boxX = padding_.left + 1.0;
    const double boxY = (size.y - boxSize) / 2.0;
    if (focused_ && enabled_) {
      const wxColour halo = mixColor(focusRing_, outer_, 0.35);
      fillRounded(*gc, boxX - 3.0, boxY - 3.0, boxSize + 6.0, boxSize + 6.0,
                  radius_ + 2.0, halo, false, halo, 0.0);
    }
    const wxColour boxFill =
        checked_
            ? (enabled_ ? checkedColor_ : mixColor(checkedColor_, outer_, 0.5))
            : (enabled_ ? inputBackground_ : disabledBackground_);
    const wxColour boxBorder =
        checked_ ? boxFill : (enabled_ ? inputBorder_ : disabledBorder_);
    fillRounded(*gc, boxX, boxY, boxSize, boxSize, radius_, boxFill, true,
                boxBorder, 1.0);
    if (checked_) {
      wxGraphicsPath path = gc->CreatePath();
      path.MoveToPoint(boxX + boxSize * 4.3 / 18, boxY + boxSize * 9.3 / 18);
      path.AddLineToPoint(boxX + boxSize * 7.8 / 18,
                          boxY + boxSize * 12.8 / 18);
      path.AddLineToPoint(boxX + boxSize * 13.8 / 18,
                          boxY + boxSize * 5.4 / 18);
      gc->SetPen(wxPen(contrast_, 2));
      gc->SetBrush(*wxTRANSPARENT_BRUSH);
      gc->StrokePath(path);
    }
    if (!text_.empty()) {
      const double textX = boxX + boxSize + 10.0;
      gc->SetFont(font_, textColor_);
      double tw = 0.0;
      double th = 0.0;
      gc->GetTextExtent(text_, &tw, &th);
      gc->DrawText(text_, textX, (size.y - th) / 2.0);
    }
  }

  void toggle() {
    if (!enabled_)
      return;
    auto callback = callback_;
    const bool next = !checked_;
    if (callback)
      callback(next);
  }

  void OnLeftDown(wxMouseEvent& event) {
    if (!enabled_ || event.GetButton() != wxMOUSE_BTN_LEFT) {
      event.Skip();
      return;
    }
    SetFocus();
    pressed_ = true;
    if (!HasCapture())
      CaptureMouse();
    Refresh();
  }
  void OnLeftUp(wxMouseEvent& event) {
    if (!pressed_) {
      event.Skip();
      return;
    }
    const bool inside = hitTest(event.GetPosition());
    pressed_ = false;
    if (HasCapture())
      ReleaseMouse();
    Refresh();
    if (inside)
      toggle();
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
    if (key == WXK_SPACE || key == WXK_RETURN || key == WXK_NUMPAD_ENTER) {
      if (!event.IsAutoRepeat()) {
        Refresh();
        toggle();
      }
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
  void OnCaptureLost(wxMouseCaptureLostEvent&) {
    pressed_ = false;
    Refresh();
  }

  wxString text_;
  wxFont font_;
  std::function<void(bool)> callback_;
  wxColour outer_ = *wxWHITE;
  wxColour checkedColor_ = *wxBLUE;
  wxColour textColor_ = *wxBLACK;
  wxColour inputBackground_ = *wxWHITE;
  wxColour inputBorder_ = *wxBLACK;
  wxColour focusRing_ = *wxBLUE;
  wxColour contrast_ = *wxWHITE;
  bool checked_ = false;
  bool hover_ = false;
  bool pressed_ = false;
  bool focused_ = false;
  int radius_ = 4;
  int boxSize_ = 18;
  wxColour disabledBackground_, disabledBorder_;
  EdgeInsets padding_{};
};

}  // namespace

std::unique_ptr<Element> createCheckboxElement(wxWindow* parent,
                                               NodeKind kind) {
  return std::make_unique<LeafElement<CheckboxControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
