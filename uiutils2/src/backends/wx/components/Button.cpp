#include "Button.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class ButtonControl final : public Canvas {
 public:
  bool AcceptsFocus() const override { return enabled_; }
  explicit ButtonControl(wxWindow* parent) : Canvas(parent) {
    SetCursor(wxCursor(wxCURSOR_HAND));
    Bind(wxEVT_PAINT, &ButtonControl::OnPaint, this);
    Bind(wxEVT_LEFT_DOWN, &ButtonControl::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &ButtonControl::OnLeftUp, this);
    Bind(wxEVT_ENTER_WINDOW, &ButtonControl::OnEnter, this);
    Bind(wxEVT_LEAVE_WINDOW, &ButtonControl::OnLeave, this);
    Bind(wxEVT_KEY_DOWN, &ButtonControl::OnKeyDown, this);
    Bind(wxEVT_SET_FOCUS, &ButtonControl::OnFocus, this);
    Bind(wxEVT_KILL_FOCUS, &ButtonControl::OnBlur, this);
    Bind(wxEVT_MOUSE_CAPTURE_LOST, &ButtonControl::OnCaptureLost, this);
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
    text_ = toWx(node.text);
    palette_ = variantColors(theme, node.variant);
    outline_ = node.outline;
    callback_ = node.onClick;
    outer_ = inheritedBackground;
    focusRing_ = parseColor(theme.focusRing.hex(), palette_.base);
    disabledBackground_ = parseColor(theme.disabledBackground.hex(), outer_);
    disabledBorder_ = parseColor(theme.disabledBorder.hex(), outer_);
    disabledText_ = parseColor(theme.disabledText.hex(), outer_);
    buttonPaddingY_ = theme.buttonPaddingY;
    modifierBackground_ =
        node.modifier.backgroundColor.empty()
            ? wxString()
            : wxString::FromUTF8(node.modifier.backgroundColor);
    modifierForeground_ =
        node.modifier.foregroundColor.empty()
            ? wxString()
            : wxString::FromUTF8(node.modifier.foregroundColor);
    modifierBorder_ = node.modifier.borderColor.empty()
                          ? wxString()
                          : wxString::FromUTF8(node.modifier.borderColor);
    alignLeft_ = node.modifier.alignLeft;
    borderWidth_ =
        node.modifier.borderWidthPx >= 0 ? node.modifier.borderWidthPx : 1;
    radius_ =
        node.modifier.radiusPx >= 0 ? node.modifier.radiusPx : theme.radius;
    padding_ = node.modifier.paddingValue;
    buttonHeight_ =
        node.buttonSize == ButtonSize::Small
            ? theme.controlHeightSmall
            : (node.buttonSize == ButtonSize::Large ? theme.controlHeightLarge
                                                    : theme.controlHeight);
    buttonPaddingX_ =
        node.buttonSize == ButtonSize::Small
            ? theme.buttonPaddingSmallX
            : (node.buttonSize == ButtonSize::Large ? theme.buttonPaddingLargeX
                                                    : theme.buttonPaddingX);
    font_ =
        makeFont(node.buttonSize == ButtonSize::Small
                     ? theme.fontSmall
                     : (node.buttonSize == ButtonSize::Large ? theme.fontLarge
                                                             : theme.fontBody),
                 !alignLeft_);
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    SetName(text_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    TextShaper shaper(font_);
    const wxSize text = shaper.measure(text_);
    return wxSize(
        text.x + 2 * buttonPaddingX_ + 4 + padding_.left + padding_.right,
        std::max(buttonHeight_, text.y + 2 * buttonPaddingY_) + 4 +
            padding_.top + padding_.bottom);
  }

 private:
  void colors(wxColour& fill, wxColour& border, wxColour& text) const {
    const wxColour customBase =
        modifierBackground_.empty()
            ? palette_.base
            : parseColor(fromWx(modifierBackground_), palette_.base);
    if (!outline_) {
      fill = customBase;
      border = modifierBackground_.empty() ? palette_.border : customBase;
      text = palette_.contrast;
      if (!modifierBorder_.empty())
        border = parseColor(fromWx(modifierBorder_), customBase);
      if (hover_)
        fill = modifierBackground_.empty()
                   ? palette_.hover
                   : mixColor(customBase, *wxBLACK, 0.9);
      if (pressed_)
        fill = modifierBackground_.empty()
                   ? palette_.active
                   : mixColor(customBase, *wxBLACK, 0.8);
      if (!modifierForeground_.empty())
        text = parseColor(fromWx(modifierForeground_), text);
    } else {
      fill = outer_;
      border = modifierBorder_.empty()
                   ? palette_.border
                   : parseColor(fromWx(modifierBorder_), palette_.border);
      text =
          modifierForeground_.empty()
              ? palette_.outlineText
              : parseColor(fromWx(modifierForeground_), palette_.outlineText);
      if (hover_) {
        fill = palette_.base;
        text = palette_.contrast;
      }
      if (pressed_) {
        fill = palette_.active;
        text = palette_.contrast;
      }
    }
    if (!enabled_) {
      if (outline_) {
        fill = outer_;
        border = disabledBorder_;
        text = disabledText_;
      } else {
        fill = mixColor(customBase, disabledBackground_, 0.5);
        border = fill;
        text = disabledText_;
      }
    }
  }

  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    wxColour fill;
    wxColour border;
    wxColour text;
    colors(fill, border, text);
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetPen(wxPen(border, borderWidth_ > 0 ? borderWidth_ : 1));
      dc.SetBrush(wxBrush(fill));
      dc.DrawRoundedRectangle(2, 2, size.x - 4, size.y - 4, radius_);
      dc.SetFont(font_);
      dc.SetTextForeground(text);
      const wxSize extent = dc.GetTextExtent(text_);
      dc.DrawText(text_, 2 + (size.x - 4 - extent.x) / 2,
                  2 + (size.y - 4 - extent.y) / 2);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    if (focused_ && enabled_) {
      const wxColour halo = mixColor(focusRing_, outer_, 0.35);
      fillRounded(*gc, 0.0, 0.0, size.x, size.y, radius_ + 2.0, halo, false,
                  halo, 0.0);
    }
    const double x = 2.0 + padding_.left;
    const double y = 2.0 + padding_.top;
    const double w =
        std::max(0.0, size.x - 4.0 - padding_.left - padding_.right);
    const double h =
        std::max(0.0, size.y - 4.0 - padding_.top - padding_.bottom);
    fillRounded(*gc, x, y, w, h, radius_, fill, borderWidth_ > 0, border,
                borderWidth_);
    if (alignLeft_) {
      gc->SetFont(font_, text);
      double tw = 0.0;
      double th = 0.0;
      gc->GetTextExtent(text_, &tw, &th);
      gc->DrawText(text_, x + buttonPaddingX_, y + (h - th) / 2.0);
    } else {
      drawCenteredText(*gc, text_, font_, text, x, y, w, h);
    }
  }

  void trigger() {
    auto callback = callback_;
    if (callback)
      callback();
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
    const bool inside = wxRect(GetClientSize()).Contains(event.GetPosition());
    pressed_ = false;
    if (HasCapture())
      ReleaseMouse();
    Refresh();
    if (inside && enabled_)
      trigger();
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
      if (enabled_ && !event.IsAutoRepeat()) {
        Refresh();
        trigger();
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
  VariantColors palette_;
  wxColour outer_ = *wxWHITE;
  wxColour focusRing_ = *wxBLUE;
  wxColour disabledBackground_, disabledBorder_, disabledText_;
  wxString modifierBackground_;
  wxString modifierForeground_;
  wxString modifierBorder_;
  bool outline_ = false;
  bool hover_ = false;
  bool pressed_ = false;
  bool focused_ = false;
  std::function<void()> callback_;
  int radius_ = 6;
  int borderWidth_ = 1;
  int buttonHeight_ = 38;
  bool alignLeft_ = false;
  int buttonPaddingX_ = 14;
  int buttonPaddingY_ = 8;
  EdgeInsets padding_{};
};

}  // namespace

std::unique_ptr<Element> createButtonElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<ButtonControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
