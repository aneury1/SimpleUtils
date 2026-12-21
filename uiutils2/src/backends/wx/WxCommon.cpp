#include "WxCommon.h"

namespace simpleutils::gui::compose::wxbackend {

wxString toWx(const std::string& value) {
  return wxString::FromUTF8(value.data(), value.size());
}

std::string fromWx(const wxString& value) {
  return value.ToStdString(wxConvUTF8);
}

wxColour parseColor(const std::string& hex, const wxColour& fallback) {
  if (hex.empty())
    return fallback;
  std::size_t start = (!hex.empty() && hex.front() == '#') ? 1 : 0;
  std::string digits = hex.substr(start);
  if (digits.size() == 3) {
    digits = {digits[0], digits[0], digits[1], digits[1], digits[2], digits[2]};
  }
  if (digits.size() != 6)
    return fallback;
  auto nibble = [](char c) -> int {
    if (c >= '0' && c <= '9')
      return c - '0';
    if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
      return c - 'A' + 10;
    return -1;
  };
  int values[6];
  for (int i = 0; i < 6; ++i) {
    values[i] = nibble(digits[static_cast<std::size_t>(i)]);
    if (values[i] < 0)
      return fallback;
  }
  return wxColour(static_cast<unsigned char>(values[0] * 16 + values[1]),
                  static_cast<unsigned char>(values[2] * 16 + values[3]),
                  static_cast<unsigned char>(values[4] * 16 + values[5]));
}

wxColour mixColor(const wxColour& a, const wxColour& b, double amount) {
  const double t = std::max(0.0, std::min(1.0, amount));
  auto channel = [t](unsigned char x, unsigned char y) {
    return static_cast<unsigned char>(std::lround(x * t + y * (1.0 - t)));
  };
  return wxColour(channel(a.Red(), b.Red()), channel(a.Green(), b.Green()),
                  channel(a.Blue(), b.Blue()));
}

std::string g_fontFamily;

wxFont makeFont(int points, bool bold, bool monospace) {
  wxFontInfo info(std::max(1, points));
  if (bold)
    info.Bold();
  info.Family(monospace ? wxFONTFAMILY_TELETYPE : wxFONTFAMILY_SWISS);
  wxFont font(info);
  if (!monospace && !g_fontFamily.empty())
    font.SetFaceName(toWx(g_fontFamily));
  return font;
}
VariantColors variantColors(const Theme& theme, Variant variant) {
  const VariantPalette p = theme.palette(variant);
  const wxColour fallback = parseColor(theme.bodyText.hex(), *wxBLACK);
  VariantColors c;
  c.base = parseColor(p.base.hex(), fallback);
  c.hover = parseColor(p.hover.hex(), c.base);
  c.active = parseColor(p.active.hex(), c.hover);
  c.contrast = parseColor(p.contrast.hex(), *wxWHITE);
  c.subtleBackground = parseColor(p.subtleBackground.hex(), c.base);
  c.subtleBorder = parseColor(p.subtleBorder.hex(), c.base);
  c.subtleText = parseColor(p.subtleText.hex(), c.base);
  c.border = parseColor(p.border.hex(), c.base);
  c.outlineText = parseColor(p.outlineText.hex(), c.base);
  return c;
}
int fontForStyle(const Theme& theme, TextStyle style) {
  switch (style) {
    case TextStyle::Lead:
      return theme.fontLarge;
    case TextStyle::Small:
      return theme.fontSmall;
    case TextStyle::Heading1:
      return theme.fontH1;
    case TextStyle::Heading2:
      return theme.fontH2;
    case TextStyle::Heading3:
      return theme.fontH3;
    case TextStyle::Heading4:
      return theme.fontH4;
    case TextStyle::Heading5:
      return theme.fontH5;
    case TextStyle::Heading6:
      return theme.fontH6;
    case TextStyle::Body:
    case TextStyle::Muted:
    case TextStyle::Code:
      return theme.fontBody;
  }
  return theme.fontBody;
}

bool styleIsBold(TextStyle style) {
  switch (style) {
    case TextStyle::Heading1:
    case TextStyle::Heading2:
    case TextStyle::Heading3:
    case TextStyle::Heading4:
    case TextStyle::Heading5:
    case TextStyle::Heading6:
      return true;
    default:
      return false;
  }
}

wxColour colorForStyle(const Theme& theme, TextStyle style) {
  const wxColour body = parseColor(theme.bodyText.hex(), *wxBLACK);
  if (style == TextStyle::Muted)
    return parseColor(theme.mutedText.hex(), body);
  if (style == TextStyle::Code)
    return parseColor(theme.codeText.hex(), body);
  return body;
}

wxFont styleFont(const Theme& theme, TextStyle style) {
  return makeFont(fontForStyle(theme, style), styleIsBold(style),
                  style == TextStyle::Code);
}

void fillRect(wxGraphicsContext& gc, double w, double h,
              const wxColour& color) {
  gc.SetPen(*wxTRANSPARENT_PEN);
  gc.SetBrush(wxBrush(color));
  gc.DrawRectangle(0.0, 0.0, w, h);
}

void fillRounded(wxGraphicsContext& gc, double x, double y, double w, double h,
                 double radius, const wxColour& fill, bool drawBorder,
                 const wxColour& border, double borderWidth) {
  if (w <= 0.0 || h <= 0.0)
    return;
  const double r = std::max(0.0, std::min(radius, std::min(w, h) / 2.0));
  gc.SetBrush(wxBrush(fill));
  gc.SetPen(*wxTRANSPARENT_PEN);
  if (r > 0.0)
    gc.DrawRoundedRectangle(x, y, w, h, r);
  else
    gc.DrawRectangle(x, y, w, h);
  if (drawBorder && borderWidth > 0.0) {
    const double bw = std::max(1.0, borderWidth);
    const double inset = bw / 2.0;
    const double bx = x + inset;
    const double by = y + inset;
    const double bwid = w - bw;
    const double bhei = h - bw;
    if (bwid <= 0.0 || bhei <= 0.0)
      return;
    const double br =
        std::max(0.0, std::min(radius, std::min(bwid, bhei) / 2.0));
    gc.SetBrush(*wxTRANSPARENT_BRUSH);
    gc.SetPen(wxPen(border, static_cast<int>(std::ceil(bw))));
    if (br > 0.0)
      gc.DrawRoundedRectangle(bx, by, bwid, bhei, br);
    else
      gc.DrawRectangle(bx, by, bwid, bhei);
  }
}

void drawCenteredText(wxGraphicsContext& gc, const wxString& text,
                      const wxFont& font, const wxColour& color, double x,
                      double y, double w, double h) {
  gc.SetFont(font, color);
  double tw = 0.0;
  double th = 0.0;
  gc.GetTextExtent(text, &tw, &th);
  gc.DrawText(text, x + (w - tw) / 2.0, y + (h - th) / 2.0);
}

void addWindowConstraint(wxWindow* window, const Modifier& modifier) {
  const int minW =
      modifier.widthPx > 0 ? modifier.widthPx : modifier.minWidthPx;
  const int minH =
      modifier.heightPx > 0 ? modifier.heightPx : modifier.minHeightPx;
  window->SetMinSize(wxSize(minW > 0 ? minW : -1, minH > 0 ? minH : -1));
  const int maxW = modifier.widthPx > 0 ? modifier.widthPx : -1;
  const int maxH = modifier.heightPx > 0 ? modifier.heightPx : -1;
  if (maxW > 0 || maxH > 0)
    window->SetMaxSize(wxSize(maxW, maxH));
  else
    window->SetMaxSize(wxDefaultSize);
}
void drawBlock(wxGraphicsContext& gc, const TextBlock& block,
               const wxFont& font, const wxColour& color, double x, double y) {
  gc.SetFont(font, color);
  for (std::size_t i = 0; i < block.lines.size(); ++i) {
    const double lineY = y + static_cast<double>(i) * block.lineHeight +
                         (block.lineHeight - block.glyphHeight) / 2.0;
    gc.DrawText(block.lines[i], x, lineY);
  }
}

}  // namespace simpleutils::gui::compose::wxbackend
