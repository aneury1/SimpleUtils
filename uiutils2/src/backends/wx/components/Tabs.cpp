#include "Tabs.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
class TabsControl final : public Canvas {
 public:
  bool AcceptsFocus() const override { return enabled_; }
  explicit TabsControl(wxWindow* parent) : Canvas(parent) {
    SetCursor(wxCursor(wxCURSOR_HAND));
    Bind(wxEVT_PAINT, &TabsControl::OnPaint, this);
    Bind(wxEVT_LEFT_UP, &TabsControl::OnLeftUp, this);
    Bind(wxEVT_KEY_DOWN, &TabsControl::OnKeyDown, this);
    Bind(wxEVT_SET_FOCUS, &TabsControl::OnFocus, this);
    Bind(wxEVT_KILL_FOCUS, &TabsControl::OnBlur, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    labels_.clear();
    for (const std::string& label : node.options)
      labels_.push_back(toWx(label));
    selected_ = node.selected;
    if (selected_ < -1 || selected_ >= static_cast<int>(labels_.size()))
      selected_ = labels_.empty() ? -1 : 0;
    callback_ = node.onSelectionChange;
    outer_ = inheritedBackground;
    const VariantColors primary = variantColors(theme, Variant::Primary);
    activeBackground_ =
        parseColor(theme.selectionBackground.hex(), primary.subtleBackground);
    activeText_ = parseColor(theme.selectionText.hex(),
                             theme.palette(Variant::Primary).outlineText.empty()
                                 ? primary.base
                                 : primary.subtleText);
    radius_ =
        node.modifier.radiusPx >= 0 ? node.modifier.radiusPx : theme.radius;
    height_ = theme.controlHeight;
    minWidth_ = theme.tabMinWidth;
    padX_ = theme.tabPaddingX;
    textColor_ = parseColor(theme.mutedText.hex(), *wxBLACK);
    borderColor_ = parseColor(theme.border.hex(), *wxLIGHT_GREY);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
    if (!enabled_) {
      activeText_ = parseColor(theme.disabledText.hex(), activeText_);
      textColor_ = activeText_;
    }
    font_ = makeFont(theme.fontBody, true);
    padding_ = node.modifier.paddingValue;
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    int width = padding_.left + padding_.right;
    TextShaper shaper(font_);
    for (const wxString& label : labels_)
      width += std::max(minWidth_, shaper.measure(label).x + 2 * padX_);
    return wxSize(std::max(120, width),
                  height_ + padding_.top + padding_.bottom);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    const double top = padding_.top + 2.0;
    const double height =
        std::max(1.0, size.y - padding_.top - padding_.bottom - 4.0);
    double x = padding_.left;
    for (std::size_t i = 0; i < labels_.size(); ++i) {
      const int tabWidth = tabWidthFor(labels_[i]);
      const bool active = static_cast<int>(i) == selected_;
      if (active)
        fillRounded(*gc, x, top, tabWidth - 4.0, height, radius_,
                    activeBackground_, true, borderColor_, 1.0);
      gc->SetFont(font_, active ? activeText_ : textColor_);
      double tw = 0.0;
      double th = 0.0;
      gc->GetTextExtent(labels_[i], &tw, &th);
      gc->DrawText(labels_[i], x + (tabWidth - 4.0 - tw) / 2.0,
                   top + (height - th) / 2.0);
      if (active)
        fillRounded(*gc, x + 12.0, top + height - 3.0, tabWidth - 28.0, 2.0,
                    1.0, activeText_, false, activeText_, 0.0);
      x += tabWidth;
    }
  }

  int tabWidthFor(const wxString& label) const {
    TextShaper shaper(font_);
    return std::max(minWidth_, shaper.measure(label).x + 2 * padX_);
  }

  void selectAt(const wxPoint& point) {
    if (!enabled_)
      return;
    int x = padding_.left;
    for (std::size_t i = 0; i < labels_.size(); ++i) {
      const int width = tabWidthFor(labels_[i]);
      if (point.x >= x && point.x < x + width) {
        if (static_cast<int>(i) != selected_) {
          auto callback = callback_;
          if (callback)
            callback(static_cast<int>(i));
        }
        return;
      }
      x += width;
    }
  }

  void OnLeftUp(wxMouseEvent& event) {
    SetFocus();
    selectAt(event.GetPosition());
  }
  void OnKeyDown(wxKeyEvent& event) {
    int next = selected_;
    if (event.GetKeyCode() == WXK_LEFT)
      next = std::max(0, selected_ - 1);
    else if (event.GetKeyCode() == WXK_RIGHT)
      next = std::min(static_cast<int>(labels_.size()) - 1, selected_ + 1);
    else {
      event.Skip();
      return;
    }
    if (next >= 0 && next != selected_) {
      auto callback = callback_;
      if (callback)
        callback(next);
    }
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

  std::vector<wxString> labels_;
  int selected_ = -1;
  std::function<void(int)> callback_;
  wxFont font_;
  wxColour outer_ = *wxWHITE;
  wxColour activeBackground_ = *wxLIGHT_GREY;
  wxColour activeText_ = *wxBLUE;
  wxColour textColor_ = *wxBLACK;
  wxColour borderColor_ = *wxLIGHT_GREY;
  EdgeInsets padding_{};
  bool focused_ = false;
  int radius_ = 6, height_ = 38, minWidth_ = 64, padX_ = 14;
};

}  // namespace

std::unique_ptr<Element> createTabsElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<TabsControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
