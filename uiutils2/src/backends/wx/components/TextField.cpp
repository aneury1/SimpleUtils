#include "TextField.h"
#include "../EmbeddedTextEditor.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class TextInputControl final : public wxPanel {
 public:
  explicit TextInputControl(wxWindow* parent)
      : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                wxBORDER_NONE | wxTAB_TRAVERSAL) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    sizer_ = new wxBoxSizer(wxVERTICAL);
    SetSizer(sizer_);
    Bind(wxEVT_PAINT, &TextInputControl::OnPaint, this);
    Bind(wxEVT_LEFT_DOWN, &TextInputControl::OnPanelDown, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    theme_ = theme;
    outer_ = inheritedBackground;
    callback_ = node.onValueChange;
    padding_ = node.modifier.paddingValue;
    const bool multiline = node.multiline;
    const bool password = node.password;
    const bool recreate =
        !input_ || multiline != multiline_ || password != password_;
    multiline_ = multiline;
    password_ = password;
    ensureInput();
    submit_ = node.modifier.submit;
    if (!multiline_)
      input_->SetMaxLength(std::max(0, node.modifier.characterLimit));
    if (recreate && node.modifier.focusInitially)
      input_->SetFocus();

    inputBackground_ = parseColor(theme.inputBackground.hex(), *wxWHITE);
    if (!node.modifier.backgroundColor.empty())
      inputBackground_ =
          parseColor(node.modifier.backgroundColor, inputBackground_);
    if (!enabled_)
      inputBackground_ =
          parseColor(theme.disabledBackground.hex(), inputBackground_);
    inputBorder_ = parseColor(theme.inputBorder.hex(), *wxBLACK);
    if (!enabled_)
      inputBorder_ = parseColor(theme.disabledBorder.hex(), inputBorder_);
    focusBorder_ = parseColor(theme.focusRing.hex(), inputBorder_);
    focusRing_ = focusBorder_;
    if (!node.modifier.borderColor.empty())
      inputBorder_ = parseColor(node.modifier.borderColor, inputBorder_);
    updateFocusBorder();
    textColor_ = parseColor(theme.bodyText.hex(), *wxBLACK);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
    if (!enabled_)
      textColor_ = parseColor(theme.disabledText.hex(), textColor_);
    radius_ =
        node.modifier.radiusPx >= 0 ? node.modifier.radiusPx : theme.radius;
    borderWidth_ =
        node.modifier.borderWidthPx >= 0 ? node.modifier.borderWidthPx : 1;
    font_ = makeFont(theme.fontBody, false);

    const wxString value = toWx(node.value);
    if (input_->GetValue() != value) {
      updating_ = true;
      input_->ChangeValue(value);
      updating_ = false;
    }
    const wxString hint = toWx(node.placeholder);
    if (hint != placeholder_) {
      placeholder_ = hint;
      if (!multiline_)
        input_->SetHint(placeholder_);
    }
    input_->SetFont(font_);
    input_->SetForegroundColour(textColor_);
    input_->SetBackgroundColour(inputBackground_);
    if (input_->IsEnabled() != enabled_)
      input_->Enable(enabled_);
    input_->SetEditable(enabled_ && !node.readOnly);
    rebuildSizer();
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    SetName(placeholder_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(260 + padding_.left + padding_.right,
                  (multiline_ ? theme_.textAreaHeight : theme_.controlHeight) +
                      padding_.top + padding_.bottom);
  }

 private:
  void ensureInput() {
    const bool wrongKind = input_ && (multiline_ != createdMultiline_ ||
                                      password_ != createdPassword_);
    if (input_ && !wrongKind)
      return;
    if (input_) {
      sizer_->Clear(false);
      input_->Destroy();
      input_ = nullptr;
    }
    long style = 0;
    if (multiline_)
      style |= wxTE_MULTILINE;
    else if (password_)
      style |= wxTE_PASSWORD;
    input_ = new EmbeddedTextEditor(this, style);
    input_->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& e) {
      if (!multiline_ && (e.GetKeyCode() == WXK_RETURN ||
                          e.GetKeyCode() == WXK_NUMPAD_ENTER)) {
        auto action = submit_;
        if (action)
          action();
        else
          input_->Navigate();
      } else
        e.Skip();
    });
    createdMultiline_ = multiline_;
    createdPassword_ = password_;
    input_->Bind(wxEVT_TEXT, &TextInputControl::OnTextChanged, this);
    input_->Bind(wxEVT_SET_FOCUS, &TextInputControl::OnFocus, this);
    input_->Bind(wxEVT_KILL_FOCUS, &TextInputControl::OnBlur, this);
  }

  void rebuildSizer() {
    if (!input_)
      return;
    sizer_->Clear(false);
    const int ring = 2;
    const int horizontal =
        ring + std::max(std::max(0, theme_.inputPaddingX - 4), borderWidth_) +
        std::max(padding_.left, padding_.right);
    const int vertical =
        ring + (multiline_ ? 6 : 4) + std::max(padding_.top, padding_.bottom);
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    row->Add(input_, 1, wxEXPAND | wxTOP | wxBOTTOM, vertical);
    sizer_->Add(row, 1, wxEXPAND | wxLEFT | wxRIGHT, horizontal);
    Layout();
  }

  void updateFocusBorder() {
    border_ = focused_ && enabled_ ? focusBorder_ : inputBorder_;
  }

  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetPen(wxPen(border_, 1));
      dc.SetBrush(wxBrush(inputBackground_));
      dc.DrawRoundedRectangle(2, 2, size.x - 4, size.y - 4, radius_);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    if (focused_ && enabled_) {
      const wxColour halo = mixColor(focusRing_, outer_, 0.35);
      fillRounded(*gc, 0.0, 0.0, size.x, size.y, radius_ + 2.0, halo, false,
                  halo, 0.0);
    }
    fillRounded(*gc, 2.0, 2.0, std::max(0.0, size.x - 4.0),
                std::max(0.0, size.y - 4.0), radius_, inputBackground_,
                borderWidth_ > 0, border_, borderWidth_);
  }

  void OnPanelDown(wxMouseEvent& event) {
    if (input_ && enabled_)
      input_->SetFocus();
    event.Skip();
  }
  void OnTextChanged(wxCommandEvent& event) {
    event.Skip();
    if (updating_ || !input_)
      return;
    auto callback = callback_;
    const std::string value = fromWx(input_->GetValue());
    if (callback)
      callback(value);
  }
  void OnFocus(wxFocusEvent& event) {
    event.Skip();
    focused_ = true;
    updateFocusBorder();
    Refresh();
  }
  void OnBlur(wxFocusEvent& event) {
    event.Skip();
    focused_ = false;
    updateFocusBorder();
    Refresh();
  }

  std::function<void()> submit_;
  wxTextCtrl* input_ = nullptr;
  wxBoxSizer* sizer_ = nullptr;
  Theme theme_;
  std::function<void(const std::string&)> callback_;
  wxFont font_;
  wxString placeholder_;
  wxColour outer_ = *wxWHITE;
  wxColour inputBackground_ = *wxWHITE;
  wxColour inputBorder_ = *wxBLACK;
  wxColour focusBorder_ = *wxBLUE;
  wxColour focusRing_ = *wxBLUE;
  wxColour border_ = *wxBLACK;
  wxColour textColor_ = *wxBLACK;
  EdgeInsets padding_{};
  int radius_ = 6;
  int borderWidth_ = 1;
  bool multiline_ = false;
  bool password_ = false;
  bool createdMultiline_ = false;
  bool createdPassword_ = false;
  bool updating_ = false;
  bool focused_ = false;
  bool enabled_ = true;
};

}  // namespace

std::unique_ptr<Element> createTextFieldElement(wxWindow* parent,
                                                NodeKind kind) {
  return std::make_unique<LeafElement<TextInputControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
