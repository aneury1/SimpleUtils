#include "CardSurface.h"

namespace simpleutils::gui::compose::wxbackend {

// A card keeps one stable content rectangle for every elevation state.
int resolvedElevation(int value, int fallback = 0) {
  return std::clamp(value < 0 ? fallback : value, 0, 24);
}

CardElevation normalizeElevation(CardElevation value) {
  value.defaultElevation = resolvedElevation(value.defaultElevation);
  value.hoveredElevation =
      resolvedElevation(value.hoveredElevation, value.defaultElevation);
  value.pressedElevation =
      resolvedElevation(value.pressedElevation, value.defaultElevation);
  value.focusedElevation =
      resolvedElevation(value.focusedElevation, value.defaultElevation);
  value.disabledElevation =
      resolvedElevation(value.disabledElevation, value.defaultElevation);
  return value;
}

int cardShadowInset(const CardElevation& value) {
  const int maximum = std::max({value.defaultElevation, value.hoveredElevation,
                                value.pressedElevation, value.focusedElevation,
                                value.disabledElevation});
  return maximum > 0 ? maximum + 2 : 0;
}
void bindPassiveCardPointer(wxWindow* window) {
  auto dispatch = [window](wxMouseEvent& event) {
    StyledPanel::DispatchPointer(window, event);
  };
  window->Bind(wxEVT_LEFT_DOWN, dispatch);
  window->Bind(wxEVT_LEFT_DCLICK, dispatch);
  window->Bind(wxEVT_LEFT_UP, dispatch);
  window->Bind(wxEVT_ENTER_WINDOW, dispatch);
  window->Bind(wxEVT_LEAVE_WINDOW, dispatch);
  window->Bind(wxEVT_MOTION, dispatch);
}

StyledPanel::StyledPanel(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
              wxBORDER_NONE | wxTAB_TRAVERSAL) {
  SetBackgroundStyle(wxBG_STYLE_PAINT);
  Bind(wxEVT_PAINT, &StyledPanel::OnPaint, this);
  bindPassiveCardPointer(this);
  Bind(wxEVT_KEY_DOWN, &StyledPanel::OnKeyDown, this);
  Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) {
    Refresh();
    event.Skip();
  });
  Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) {
    Refresh();
    event.Skip();
  });
  Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) {
    pressed_ = false;
    hover_ = false;
    Refresh();
  });
}

StyledPanel::~StyledPanel() {
  if (HasCapture())
    ReleaseMouse();
}

void StyledPanel::setContentSizer(wxBoxSizer* sizer) {
  sizer_ = sizer;
}

void StyledPanel::setStyle(const wxColour& outer, const wxColour& fill,
                           const wxColour& border, int borderWidth,
                           int radius) {
  outer_ = outer;
  fill_ = fill;
  border_ = border;
  borderWidth_ = std::max(0, borderWidth);
  radius_ = std::max(0, radius);
  SetBackgroundColour(fill_);
  Refresh();
}

void StyledPanel::setCardInteraction(bool card, bool enabled,
                                     CardElevation elevation,
                                     const wxColour& focusRing,
                                     const wxColour& shadow,
                                     std::function<void()> callback) {
  isCard_ = card;
  enabled_ = enabled;
  elevation_ = card ? normalizeElevation(elevation) : CardElevation{};
  shadowInset_ = card ? cardShadowInset(elevation_) : 0;
  focusRing_ = focusRing;
  shadow_ = shadow;
  callback_ = card ? std::move(callback) : std::function<void()>{};
  if (!clickable()) {
    pressed_ = false;
    hover_ = false;
    if (HasCapture())
      ReleaseMouse();
  }
  SetCursor(clickable() ? wxCursor(wxCURSOR_HAND) : wxNullCursor);
  Refresh();
}

bool StyledPanel::AcceptsFocus() const {
  if (isCard_ && !enabled_)
    return false;
  return clickable() || wxPanel::AcceptsFocus();
}

wxSize StyledPanel::DoGetBestSize() const {
  if (sizer_) {
    wxSize best = sizer_->CalcMin();
    if (best.x > 0 || best.y > 0)
      return best;
  }
  return wxPanel::DoGetBestSize();
}

int StyledPanel::shadowInset() const noexcept {
  return shadowInset_;
}

void StyledPanel::DispatchPointer(wxWindow* source, wxMouseEvent& event) {
  for (wxWindow* current = source; current; current = current->GetParent()) {
    auto* panel = dynamic_cast<StyledPanel*>(current);
    if (!panel || !panel->isCard_)
      continue;
    if (!panel->enabled_) {
      event.Skip();
      return;
    }
    if (panel->clickable()) {
      panel->OnPointer(source, event);
      return;
    }
  }
  event.Skip();
}

bool StyledPanel::clickable() const noexcept {
  return isCard_ && enabled_ && static_cast<bool>(callback_);
}

wxRect StyledPanel::surfaceRect() const {
  const wxSize size = GetClientSize();
  return wxRect(shadowInset_, shadowInset_,
                std::max(0, size.x - shadowInset_ * 2),
                std::max(0, size.y - shadowInset_ * 2));
}

bool StyledPanel::hit(const wxPoint& point) const {
  const wxRect rect = surfaceRect();
  if (!rect.Contains(point))
    return false;
  // Do not activate from transparent rounded corners or the shadow.
  const double r =
      std::min<double>(radius_, std::min(rect.width, rect.height) / 2.0);
  const double x = point.x - rect.x;
  const double y = point.y - rect.y;
  const double dx = std::max({0.0, r - x, x - (rect.width - r)});
  const double dy = std::max({0.0, r - y, y - (rect.height - r)});
  return dx * dx + dy * dy <= r * r;
}

int StyledPanel::currentElevation() const {
  if (!isCard_)
    return 0;
  if (!enabled_)
    return elevation_.disabledElevation;
  if (pressed_ && hover_)
    return elevation_.pressedElevation;
  if (clickable() && hover_)
    return elevation_.hoveredElevation;
  if (clickable() && HasFocus())
    return elevation_.focusedElevation;
  return elevation_.defaultElevation;
}

void StyledPanel::trigger() {
  // Copy before invoking application code: it may replace this callback
  // or schedule removal of the card.
  auto action = callback_;
  if (clickable() && action)
    action();
}

void StyledPanel::OnPointer(wxWindow* source, wxMouseEvent& event) {
  const wxPoint point =
      ScreenToClient(source->ClientToScreen(event.GetPosition()));
  if (event.LeftDown() || event.LeftDClick()) {
    if (!hit(point) || (wxWindow::GetCapture() && !HasCapture())) {
      event.Skip();
      return;
    }
    SetFocusIgnoringChildren();
    hover_ = true;
    pressed_ = true;
    if (!HasCapture())
      CaptureMouse();
    Refresh();
  } else if (event.LeftUp()) {
    if (!pressed_) {
      event.Skip();
      return;
    }
    const bool inside = hit(point);
    pressed_ = false;
    hover_ = inside;
    if (HasCapture())
      ReleaseMouse();
    Refresh();
    if (inside)
      trigger();
  } else {
    const bool next = !event.Leaving() && hit(point);
    if (hover_ != next) {
      hover_ = next;
      Refresh();
    }
    event.Skip();
  }
}

void StyledPanel::OnKeyDown(wxKeyEvent& event) {
  const int key = event.GetKeyCode();
  if (clickable() && HasFocus() &&
      (key == WXK_SPACE || key == WXK_RETURN || key == WXK_NUMPAD_ENTER)) {
    if (!event.IsAutoRepeat())
      trigger();
    return;
  }
  event.Skip();
}

void StyledPanel::OnPaint(wxPaintEvent&) {
  wxAutoBufferedPaintDC dc(this);
  const wxSize size = GetClientSize();
  const wxRect rect = surfaceRect();
  const int elevation = currentElevation();
  wxColour stroke = border_;
  int strokeWidth = borderWidth_;
  // Use the border and elevation for interaction feedback. Descendant
  // controls keep their normal fill, so hover never creates mismatched
  // background rectangles behind text and nested layouts.
  if (clickable() && HasFocus()) {
    stroke = focusRing_;
    strokeWidth = std::max(2, strokeWidth);
  } else if (clickable() && (hover_ || pressed_)) {
    stroke = mixColor(focusRing_, border_, pressed_ ? 0.85 : 0.50);
    strokeWidth = std::max(1, strokeWidth);
  }
  std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
  if (!gc) {
    dc.SetBackground(wxBrush(outer_));
    dc.Clear();
    if (rect.width > 0 && rect.height > 0) {
      dc.SetBrush(wxBrush(fill_));
      dc.SetPen(strokeWidth > 0 ? wxPen(stroke, strokeWidth)
                                : *wxTRANSPARENT_PEN);
      dc.DrawRoundedRectangle(rect.x, rect.y, rect.width, rect.height, radius_);
    }
    return;
  }
  fillRect(*gc, size.x, size.y, outer_);
  if (rect.width <= 0 || rect.height <= 0)
    return;
  // Layered soft shadow, constrained to this native panel. Subtle
  // blending also works without relying on transparent native windows.
  for (int blur = elevation; blur > 0; --blur) {
    const double spread = blur * 0.65;
    const double offset = elevation * 0.30;
    const double opacity = 0.035 + 0.12 * (1.0 - static_cast<double>(blur) /
                                                     std::max(1, elevation));
    const wxColour shadow = mixColor(shadow_, outer_, opacity);
    fillRounded(*gc, rect.x - spread, rect.y + offset - spread,
                rect.width + spread * 2, rect.height + spread * 2,
                radius_ + spread, shadow, false, shadow, 0.0);
  }
  fillRounded(*gc, rect.x, rect.y, rect.width, rect.height, radius_, fill_,
              strokeWidth > 0, stroke, strokeWidth);
}

}  // namespace simpleutils::gui::compose::wxbackend
