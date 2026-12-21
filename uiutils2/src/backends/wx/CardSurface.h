#pragma once
#include "WxCommon.h"

namespace simpleutils::gui::compose::wxbackend {

CardElevation normalizeElevation(CardElevation value);
int cardShadowInset(const CardElevation& value);
void bindPassiveCardPointer(wxWindow* window);

/// Double-buffered surface, shared by ordinary containers and styled cards.
/// Only cards with a callback participate in pointer/keyboard activation.
class StyledPanel final : public wxPanel {
 public:
  explicit StyledPanel(wxWindow* parent);

  ~StyledPanel() override;

  void setContentSizer(wxBoxSizer* sizer);

  void setStyle(const wxColour& outer, const wxColour& fill,
                const wxColour& border, int borderWidth, int radius);

  void setCardInteraction(bool card, bool enabled, CardElevation elevation,
                          const wxColour& focusRing, const wxColour& shadow,
                          std::function<void()> callback);

  bool AcceptsFocus() const override;

  wxSize DoGetBestSize() const override;

  int shadowInset() const noexcept;

  /// The nearest enabled clickable card owns passive descendant events.
  /// A disabled card blocks activation of cards outside it. Interactive
  /// leaves are never wired to this dispatcher.
  static void DispatchPointer(wxWindow* source, wxMouseEvent& event);

 private:
  bool clickable() const noexcept;

  wxRect surfaceRect() const;

  bool hit(const wxPoint& point) const;

  int currentElevation() const;

  void trigger();

  void OnPointer(wxWindow* source, wxMouseEvent& event);

  void OnKeyDown(wxKeyEvent& event);

  void OnPaint(wxPaintEvent&);

  wxBoxSizer* sizer_ = nullptr;
  wxColour outer_ = *wxWHITE;
  wxColour fill_ = *wxWHITE;
  wxColour border_ = *wxBLACK;
  wxColour focusRing_ = *wxBLUE;
  wxColour shadow_ = *wxBLACK;
  int borderWidth_ = 0;
  int radius_ = 0;
  bool isCard_ = false;
  bool enabled_ = true;
  bool hover_ = false;
  bool pressed_ = false;
  CardElevation elevation_{};
  int shadowInset_ = 0;
  std::function<void()> callback_;
};

}  // namespace simpleutils::gui::compose::wxbackend
