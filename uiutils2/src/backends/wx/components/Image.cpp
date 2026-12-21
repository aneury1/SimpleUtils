#include "Image.h"
#include "../../../components/ImageLayout.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
// Restrict both graphics and fallback DC painting to the same rounded
// content region, including Crop and None scaling modes.
wxRegion roundedRegion(const wxRect& rect, int radius) {
  const int r =
      std::max(0, std::min(radius, std::min(rect.width, rect.height) / 2));
  if (r <= 0)
    return wxRegion(rect);
  wxRegion region;
  if (rect.height > 2 * r)
    region.Union(rect.x, rect.y + r, rect.width, rect.height - 2 * r);
  for (int i = 0; i < r; ++i) {
    const double dy = r - i - 0.5;
    const int inset = std::max(
        0,
        r - static_cast<int>(std::sqrt(r * static_cast<double>(r) - dy * dy)));
    const int width = rect.width - 2 * inset;
    if (width > 0) {
      region.Union(rect.x + inset, rect.y + i, width, 1);
      region.Union(rect.x + inset, rect.y + rect.height - i - 1, width, 1);
    }
  }
  return region;
}

class ImageControl final : public Canvas {
 public:
  explicit ImageControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &ImageControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    outer_ = inheritedBackground;
    // A theme-only recomposition must not decode the same source again.
    if (!loaded_ || sourceKind_ != node.imageSourceKind ||
        source_ != node.binary) {
      loaded_ = true;
      sourceKind_ = node.imageSourceKind;
      source_ = node.binary;
      bitmap_ = wxBitmap();
      if (!source_.empty()) {
        wxLogNull quiet;
        wxImage image;
        bool ok = false;
        if (sourceKind_ == ImageSourceKind::File)
          ok = image.LoadFile(toWx(source_), wxBITMAP_TYPE_ANY);
        else {
          wxMemoryInputStream stream(source_.data(), source_.size());
          ok = image.LoadFile(stream, wxBITMAP_TYPE_ANY);
        }
        if (ok && image.IsOk()) {
          if (!image.HasAlpha())
            image.InitAlpha();
          bitmap_ = wxBitmap(image);
        }
      }
    }

    background_ = parseColor(theme.imageBackground.hex(), outer_);
    placeholderBackground_ =
        parseColor(theme.imagePlaceholderBackground.hex(),
                   parseColor(theme.surfaceAlt.hex(), background_));
    placeholderText_ = parseColor(theme.imagePlaceholderText.hex(),
                                  parseColor(theme.mutedText.hex(), *wxBLACK));
    border_ = parseColor(theme.imageBorderColor.hex(),
                         parseColor(theme.border.hex(), outer_));
    if (!node.modifier.backgroundColor.empty()) {
      background_ = parseColor(node.modifier.backgroundColor, background_);
      placeholderBackground_ = background_;
    }
    if (!node.modifier.foregroundColor.empty())
      placeholderText_ =
          parseColor(node.modifier.foregroundColor, placeholderText_);
    if (!node.modifier.borderColor.empty())
      border_ = parseColor(node.modifier.borderColor, border_);
    radius_ = std::max(0, node.modifier.radiusPx >= 0 ? node.modifier.radiusPx
                                                      : theme.imageRadius);
    borderWidth_ = std::max(0, node.modifier.borderWidthPx >= 0
                                   ? node.modifier.borderWidthPx
                                   : theme.imageBorderWidth);
    padding_ = node.modifier.paddingValue;
    padding_.top = std::max(0, padding_.top);
    padding_.right = std::max(0, padding_.right);
    padding_.bottom = std::max(0, padding_.bottom);
    padding_.left = std::max(0, padding_.left);
    scale_ = node.imageContentScale;
    showPlaceholder_ = node.imageShowPlaceholder;
    placeholder_ = toWx(node.placeholder);
    font_ = makeFont(theme.fontSmall, false);
    const auto description = toWx(node.text);
    SetName(description.empty() ? wxString("Image") : description);
    if (!description.empty())
      SetToolTip(description);
    else
      UnsetToolTip();

    const int width = node.modifier.widthPx > 0
                          ? std::max(1, node.modifier.widthPx - padding_.left -
                                            padding_.right)
                          : node.imageWidth;
    const int height = node.modifier.heightPx > 0
                           ? std::max(1, node.modifier.heightPx - padding_.top -
                                             padding_.bottom)
                           : node.imageHeight;
    preferred_ = ::simpleutils::gui::compose::detail::preferredImageSize(
        width, height, bitmap_.IsOk() ? bitmap_.GetWidth() : 0,
        bitmap_.IsOk() ? bitmap_.GetHeight() : 0);
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(preferred_.width + padding_.left + padding_.right,
                  preferred_.height + padding_.top + padding_.bottom);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    dc.SetBackground(wxBrush(outer_));
    dc.Clear();
    const wxSize size = GetClientSize();
    const wxRect bounds(padding_.left, padding_.top,
                        std::max(0, size.x - padding_.left - padding_.right),
                        std::max(0, size.y - padding_.top - padding_.bottom));
    if (bounds.width <= 0 || bounds.height <= 0)
      return;
    const auto region = roundedRegion(bounds, radius_);
    const bool valid = bitmap_.IsOk();
    const wxColour fill =
        !valid && showPlaceholder_ ? placeholderBackground_ : background_;
    const auto placement = ::simpleutils::gui::compose::detail::imagePlacement(
        scale_, valid ? bitmap_.GetWidth() : 0, valid ? bitmap_.GetHeight() : 0,
        bounds.width, bounds.height);
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (gc) {
      gc->PushState();
      gc->Clip(region);
      gc->SetPen(*wxTRANSPARENT_PEN);
      gc->SetBrush(wxBrush(fill));
      gc->DrawRectangle(bounds.x, bounds.y, bounds.width, bounds.height);
      if (valid) {
        gc->DrawBitmap(bitmap_, bounds.x + placement.x, bounds.y + placement.y,
                       placement.width, placement.height);
      } else if (showPlaceholder_) {
        drawCenteredText(*gc, placeholder_, font_, placeholderText_, bounds.x,
                         bounds.y, bounds.width, bounds.height);
      }
      if (borderWidth_ > 0) {
        const double inset = borderWidth_ / 2.0;
        const double w = bounds.width - 2 * inset,
                     h = bounds.height - 2 * inset;
        if (w > 0 && h > 0) {
          gc->SetBrush(*wxTRANSPARENT_BRUSH);
          gc->SetPen(wxPen(border_, borderWidth_));
          const double r = std::clamp(radius_ - inset, 0.0, std::min(w, h) / 2);
          if (r > 0)
            gc->DrawRoundedRectangle(bounds.x + inset, bounds.y + inset, w, h,
                                     r);
          else
            gc->DrawRectangle(bounds.x + inset, bounds.y + inset, w, h);
        }
      }
      gc->PopState();
      return;
    }

    // Fallback for environments where a wxGraphicsContext cannot be created.
    dc.SetDeviceClippingRegion(region);
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(fill));
    dc.DrawRectangle(bounds);
    if (valid) {
      wxMemoryDC sourceDC;
      sourceDC.SelectObject(bitmap_);
      // StretchBlit from only the visible source area to avoid allocating
      // an oversized scaled image when Crop or None exceeds the viewport.
      const double left = std::max(0.0, placement.x);
      const double top = std::max(0.0, placement.y);
      const double right =
          std::min<double>(bounds.width, placement.x + placement.width);
      const double bottom =
          std::min<double>(bounds.height, placement.y + placement.height);
      if (right > left && bottom > top) {
        const int sw = bitmap_.GetWidth(), sh = bitmap_.GetHeight();
        const int sx = std::clamp(
            static_cast<int>((left - placement.x) * sw / placement.width), 0,
            sw - 1);
        const int sy = std::clamp(
            static_cast<int>((top - placement.y) * sh / placement.height), 0,
            sh - 1);
        const int ex =
            std::clamp(static_cast<int>(std::ceil((right - placement.x) * sw /
                                                  placement.width)),
                       sx + 1, sw);
        const int ey =
            std::clamp(static_cast<int>(std::ceil((bottom - placement.y) * sh /
                                                  placement.height)),
                       sy + 1, sh);
        dc.StretchBlit(bounds.x + static_cast<int>(std::round(left)),
                       bounds.y + static_cast<int>(std::round(top)),
                       std::max(1, static_cast<int>(std::round(right - left))),
                       std::max(1, static_cast<int>(std::round(bottom - top))),
                       &sourceDC, sx, sy, ex - sx, ey - sy, wxCOPY, true);
      }
      sourceDC.SelectObject(wxNullBitmap);
    } else if (showPlaceholder_) {
      dc.SetFont(font_);
      dc.SetTextForeground(placeholderText_);
      dc.DrawLabel(placeholder_, bounds, wxALIGN_CENTER);
    }
    if (borderWidth_ > 0) {
      dc.SetPen(wxPen(border_, borderWidth_));
      dc.SetBrush(*wxTRANSPARENT_BRUSH);
      dc.DrawRoundedRectangle(
          bounds, std::min(radius_, std::min(bounds.width, bounds.height) / 2));
    }
    dc.DestroyClippingRegion();
  }

  ImageSourceKind sourceKind_ = ImageSourceKind::EncodedBytes;
  std::string source_;
  bool loaded_ = false, showPlaceholder_ = true;
  wxBitmap bitmap_;
  wxColour outer_, background_, placeholderBackground_, placeholderText_,
      border_;
  wxFont font_;
  wxString placeholder_;
  ContentScale scale_ = ContentScale::Fit;
  EdgeInsets padding_{};
  ::simpleutils::gui::compose::detail::ImageSize preferred_{96, 72};
  int radius_ = 0, borderWidth_ = 0;
};

}  // namespace

std::unique_ptr<Element> createImageElement(wxWindow* parent, NodeKind kind) {
  return std::make_unique<LeafElement<ImageControl>>(parent, kind);
}

}  // namespace simpleutils::gui::compose::wxbackend
