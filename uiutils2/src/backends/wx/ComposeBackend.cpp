#if UIUTILS_HAS_OPENGL
#include <GL/glew.h>
#include <wx/glcanvas.h>
#endif
#include <wx/spinctrl.h>
#include <chrono>
#include <compose/Compose.hpp>
#include <compose/Drawing.hpp>
#include <compose/OpenGL.hpp>
#include <compose/Platform.hpp>
#include <compose/opengl/ShaderProgram.hpp>

#include <wx/bmpbndl.h>
#include <wx/busyinfo.h>
#include <wx/clipbrd.h>
#include <wx/config.h>
#include <wx/dcbuffer.h>
#include <wx/dirdlg.h>
#include <wx/dnd.h>
#if UIUTILS_HAS_MEDIA
#include <wx/mediactrl.h>
#include <wx/uri.h>
#endif
#include <wx/filename.h>
#include <wx/fontenum.h>
#include <wx/graphics.h>
#include <wx/log.h>
#include <wx/menu.h>
#include <wx/mstream.h>
#include <wx/print.h>
#include <wx/progdlg.h>
#include <wx/scrolwin.h>
#include <wx/snglinst.h>
#include <wx/stdpaths.h>
#include <wx/utils.h>
#include <wx/vlbox.h>
#include <wx/weakref.h>
#include <wx/wupdlock.h>
#include <wx/wx.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace simpleutils::gui::compose {
namespace {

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
  // Optional trailing alpha: #rrggbbaa.
  if (digits.size() != 6 && digits.size() != 8)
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
  int values[8] = {0, 0, 0, 0, 0, 0, 15, 15};
  for (int i = 0; i < static_cast<int>(digits.size()); ++i) {
    values[i] = nibble(digits[static_cast<std::size_t>(i)]);
    if (values[i] < 0)
      return fallback;
  }
  return wxColour(static_cast<unsigned char>(values[0] * 16 + values[1]),
                  static_cast<unsigned char>(values[2] * 16 + values[3]),
                  static_cast<unsigned char>(values[4] * 16 + values[5]),
                  static_cast<unsigned char>(values[6] * 16 + values[7]));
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

wxFont makeFont(int points, bool bold, bool monospace = false) {
  wxFontInfo info(std::max(1, points));
  if (bold)
    info.Bold();
  info.Family(monospace ? wxFONTFAMILY_TELETYPE : wxFONTFAMILY_SWISS);
  wxFont font(info);
  if (!monospace && !g_fontFamily.empty())
    font.SetFaceName(toWx(g_fontFamily));
  return font;
}

struct VariantColors {
  wxColour base;
  wxColour hover;
  wxColour active;
  wxColour contrast;
  wxColour subtleBackground;
  wxColour subtleBorder;
  wxColour subtleText;
  wxColour border;
};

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
  return c;
}

struct TextBlock {
  std::vector<wxString> lines;
  int width = 0;
  int height = 0;
  int lineHeight = 0;
  int glyphHeight = 0;
};

/// Wraps UTF-8 text using the same font metrics as the painters. A maxWidth
/// of zero or less keeps explicit line breaks but does not wrap.
class TextShaper {
 public:
  explicit TextShaper(const wxFont& font) : font_(font) {
    if (wxGraphicsRenderer* renderer =
            wxGraphicsRenderer::GetDefaultRenderer()) {
      context_.reset(renderer->CreateMeasuringContext());
      if (context_)
        context_->SetFont(font_, *wxBLACK);
    }
  }

  wxSize measure(const wxString& text) {
    if (text.empty())
      return wxSize(0, 0);
    if (context_) {
      double w = 0.0;
      double h = 0.0;
      context_->GetTextExtent(text, &w, &h);
      return wxSize(static_cast<int>(std::ceil(w)),
                    static_cast<int>(std::ceil(h)));
    }
    wxScreenDC dc;
    dc.SetFont(font_);
    int w = 0;
    int h = 0;
    dc.GetTextExtent(text, &w, &h);
    return wxSize(w, h);
  }

  TextBlock layout(const std::string& text, int maxWidth,
                   double lineHeight = 1.5) {
    TextBlock block;
    const wxSize metrics = measure("Ag");
    block.glyphHeight = std::max(1, metrics.y);
    block.lineHeight =
        std::max(block.glyphHeight,
                 static_cast<int>(std::ceil(block.glyphHeight * lineHeight)));

    std::size_t start = 0;
    for (;;) {
      const std::size_t pos = text.find('\n', start);
      const wxString paragraph = toWx(text.substr(
          start, pos == std::string::npos ? std::string::npos : pos - start));
      layoutParagraph(paragraph, maxWidth, block);
      if (pos == std::string::npos)
        break;
      start = pos + 1;
    }
    block.height = static_cast<int>(block.lines.size()) * block.lineHeight;
    return block;
  }

 private:
  void addLine(const wxString& line, int, TextBlock& block) {
    block.lines.push_back(line);
    block.width = std::max(block.width, measure(line).x);
  }

  void layoutParagraph(const wxString& paragraph, int maxWidth,
                       TextBlock& block) {
    std::vector<wxString> words;
    wxString word;
    for (wxUniChar ch : paragraph) {
      if (ch == ' ' || ch == '\t' || ch == '\r') {
        if (!word.empty()) {
          words.push_back(word);
          word.clear();
        }
      } else {
        word += ch;
      }
    }
    if (!word.empty())
      words.push_back(word);
    if (words.empty()) {
      block.lines.emplace_back();
      return;
    }

    const bool wrap = maxWidth > 0;
    wxString line;
    for (const wxString& item : words) {
      if (!line.empty()) {
        const wxString candidate = line + wxString(" ") + item;
        if (!wrap || measure(candidate).x <= maxWidth) {
          line = candidate;
          continue;
        }
        addLine(line, 0, block);
        line.clear();
      }
      if (!wrap || measure(item).x <= maxWidth) {
        line = item;
        continue;
      }
      wxString chunk;
      for (wxUniChar ch : item) {
        wxString candidate = chunk;
        candidate += ch;
        if (!chunk.empty() && measure(candidate).x > maxWidth) {
          addLine(chunk, 0, block);
          chunk.clear();
          chunk += ch;
        } else {
          chunk = candidate;
        }
      }
      line = chunk;
    }
    if (!line.empty())
      addLine(line, 0, block);
  }

  wxFont font_;
  std::unique_ptr<wxGraphicsContext> context_;
};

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
    return parseColor("#d63384", body);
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

/// Double-buffered panel that paints a Bootstrap-like rounded surface. Child
/// controls are laid out by a wxBoxSizer owned by the reconciler.
class StyledPanel final : public wxPanel {
 public:
  explicit StyledPanel(wxWindow* parent)
      : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                wxBORDER_NONE | wxTAB_TRAVERSAL) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    Bind(wxEVT_PAINT, &StyledPanel::OnPaint, this);
  }

  void setContentSizer(wxBoxSizer* sizer) { sizer_ = sizer; }

  void setStyle(const wxColour& outer, const wxColour& fill,
                const wxColour& border, int borderWidth, int radius) {
    outer_ = outer;
    fill_ = fill;
    border_ = border;
    borderWidth_ = std::max(0, borderWidth);
    radius_ = std::max(0, radius);
    SetBackgroundColour(fill_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    if (sizer_) {
      wxSize best = sizer_->CalcMin();
      if (best.x > 0 || best.y > 0)
        return best;
    }
    return wxPanel::DoGetBestSize();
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
    fillRounded(*gc, 0.0, 0.0, size.x, size.y, radius_, fill_, borderWidth_ > 0,
                border_, borderWidth_);
  }

  wxBoxSizer* sizer_ = nullptr;
  wxColour outer_ = *wxWHITE;
  wxColour fill_ = *wxWHITE;
  wxColour border_ = *wxBLACK;
  int borderWidth_ = 0;
  int radius_ = 0;
};

/// Base for the reconciler's typed elements. The wxWindow ownership stays with
/// the wx parent; Element only destroys its outer window when it is removed.
class Element {
 public:
  explicit Element(NodeKind kind) : kind(kind) {}
  virtual ~Element() = default;
  Element(const Element&) = delete;
  Element& operator=(const Element&) = delete;

  void update(const Node& node, const Theme& theme,
              const wxColour& inheritedBackground, bool parentEnabled) {
    key = node.key;
    enabled = parentEnabled && node.modifier.isEnabled;
    apply(node, theme, inheritedBackground);
  }

  virtual wxWindow* outerWindow() = 0;
  virtual wxWindow* contentWindow() { return outerWindow(); }
  virtual bool isContainer() const { return false; }
  virtual void apply(const Node& node, const Theme& theme,
                     const wxColour& inheritedBackground) = 0;

  NodeKind kind;
  std::string key;
  bool enabled = true;
};

class Canvas : public wxControl {
 public:
  explicit Canvas(wxWindow* parent)
      : wxControl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                  wxBORDER_NONE | wxWANTS_CHARS) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
  }

  bool AcceptsFocus() const override { return false; }

 protected:
  bool enabled_ = true;
};

void drawBlock(wxGraphicsContext& gc, const TextBlock& block,
               const wxFont& font, const wxColour& color, double x, double y) {
  gc.SetFont(font, color);
  for (std::size_t i = 0; i < block.lines.size(); ++i) {
    const double lineY = y + static_cast<double>(i) * block.lineHeight +
                         (block.lineHeight - block.glyphHeight) / 2.0;
    gc.DrawText(block.lines[i], x, lineY);
  }
}

class LabelControl final : public Canvas {
 public:
  explicit LabelControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &LabelControl::OnPaint, this);
    Bind(wxEVT_SIZE, &LabelControl::OnSize, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    rawText_ = toWx(node.text);
    style_ = node.textStyle;
    padding_ = node.modifier.paddingValue;
    minWidthFloor_ = node.modifier.minWidthPx;
    minHeightFloor_ = node.modifier.minHeightPx;
    fixedWidth_ = node.modifier.widthPx;
    fixedHeight_ = node.modifier.heightPx;
    font_ = styleFont(theme, style_);
    lineHeight_ = theme.lineHeight;
    wxColour color = colorForStyle(theme, style_);
    if (!node.modifier.foregroundColor.empty())
      color = parseColor(node.modifier.foregroundColor, color);
    if (!enabled_)
      color = parseColor(theme.disabledText.hex(), color);
    color_ = color;
    background_ =
        node.modifier.backgroundColor.empty()
            ? inheritedBackground
            : parseColor(node.modifier.backgroundColor, inheritedBackground);
    // A newly created control can be only a few pixels wide before layout.
    // Preserve the intrinsic width when a row measures its unweighted labels.
    naturalWidth_ = TextShaper(font_).layout(node.text, 0).width;
    wrapWidth_ = -1;
    relayout();
    updateBounds();
    SetName(rawText_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(naturalWidth_ + padding_.left + padding_.right,
                  block_.height + padding_.top + padding_.bottom);
  }

 private:
  int naturalWidth_ = 0;
  double lineHeight_ = 1.5;
  void relayout() {
    int contentWidth = 0;
    if (fixedWidth_ > 0) {
      contentWidth = std::max(1, fixedWidth_ - padding_.left - padding_.right);
    } else if (wrapWidth_ > 0) {
      contentWidth = wrapWidth_;
    } else if (GetClientSize().x > 0 && IsShownOnScreen()) {
      contentWidth =
          std::max(1, GetClientSize().x - padding_.left - padding_.right);
    }
    wrapWidth_ = contentWidth;
    TextShaper shaper(font_);
    block_ = shaper.layout(fromWx(rawText_), contentWidth, lineHeight_);
  }

  void updateBounds() {
    const int bestWidth = block_.width + padding_.left + padding_.right;
    const int bestHeight = block_.height + padding_.top + padding_.bottom;
    const int minW = fixedWidth_ > 0 ? fixedWidth_ : minWidthFloor_;
    const int minH =
        fixedHeight_ > 0 ? fixedHeight_ : std::max(minHeightFloor_, bestHeight);
    SetMinSize(wxSize(minW > 0 ? minW : -1, minH > 0 ? minH : -1));
    if (fixedWidth_ > 0 || fixedHeight_ > 0)
      SetMaxSize(wxSize(fixedWidth_ > 0 ? fixedWidth_ : -1,
                        fixedHeight_ > 0 ? fixedHeight_ : -1));
    else
      SetMaxSize(wxDefaultSize);
    InvalidateBestSize();
    (void)bestWidth;
  }

  void OnSize(wxSizeEvent& event) {
    event.Skip();
    if (adjusting_)
      return;
    int available = fixedWidth_ > 0 ? fixedWidth_ : GetClientSize().x;
    if (available <= 0)
      return;
    const int contentWidth =
        std::max(1, available - padding_.left - padding_.right);
    if (contentWidth == wrapWidth_)
      return;
    wrapWidth_ = contentWidth;
    relayout();
    updateBounds();
    if (wxWindow* parent = GetParent()) {
      adjusting_ = true;
      parent->Layout();
      adjusting_ = false;
    }
  }

  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(background_));
      dc.Clear();
      dc.SetFont(font_);
      dc.SetTextForeground(color_);
      for (std::size_t i = 0; i < block_.lines.size(); ++i)
        dc.DrawText(block_.lines[i], padding_.left,
                    padding_.top + static_cast<int>(i) * block_.lineHeight);
      return;
    }
    fillRect(*gc, size.x, size.y, background_);
    drawBlock(*gc, block_, font_, color_, padding_.left, padding_.top);
  }

  wxString rawText_;
  TextStyle style_ = TextStyle::Body;
  wxFont font_;
  wxColour color_ = *wxBLACK;
  wxColour background_ = *wxWHITE;
  TextBlock block_;
  EdgeInsets padding_{};
  int minWidthFloor_ = 0;
  int minHeightFloor_ = 0;
  int fixedWidth_ = 0;
  int fixedHeight_ = 0;
  int wrapWidth_ = -1;
  bool adjusting_ = false;
};

class AlertControl final : public Canvas {
 public:
  explicit AlertControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &AlertControl::OnPaint, this);
    Bind(wxEVT_SIZE, &AlertControl::OnSize, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    rawText_ = toWx(node.text);
    const VariantColors colors = variantColors(theme, node.variant);
    outer_ = inheritedBackground;
    background_ = colors.subtleBackground;
    border_ = colors.subtleBorder;
    textColor_ = enabled_
                     ? colors.subtleText
                     : parseColor(theme.disabledText.hex(), colors.subtleText);
    if (!node.modifier.backgroundColor.empty())
      background_ = parseColor(node.modifier.backgroundColor, background_);
    if (!node.modifier.borderColor.empty())
      border_ = parseColor(node.modifier.borderColor, border_);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
    if (!enabled_)
      textColor_ = parseColor(theme.disabledText.hex(), textColor_);
    borderWidth_ =
        node.modifier.borderWidthPx >= 0 ? node.modifier.borderWidthPx : 1;
    radius_ =
        node.modifier.radiusPx >= 0 ? node.modifier.radiusPx : theme.radius;
    font_ = makeFont(theme.fontBody, false);
    padding_ = node.modifier.hasPadding ? node.modifier.paddingValue
                                        : EdgeInsets{12, 16, 12, 16};
    minWidthFloor_ = node.modifier.minWidthPx;
    minHeightFloor_ = node.modifier.minHeightPx;
    fixedWidth_ = node.modifier.widthPx;
    fixedHeight_ = node.modifier.heightPx;
    wrapWidth_ = -1;
    relayout();
    updateBounds();
    SetName(rawText_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(block_.width + padding_.left + padding_.right,
                  block_.height + padding_.top + padding_.bottom);
  }

 private:
  void relayout() {
    int contentWidth = 0;
    if (fixedWidth_ > 0) {
      contentWidth = std::max(1, fixedWidth_ - padding_.left - padding_.right);
    } else if (wrapWidth_ > 0) {
      contentWidth = wrapWidth_;
    } else if (GetClientSize().x > 0) {
      contentWidth =
          std::max(1, GetClientSize().x - padding_.left - padding_.right);
    }
    wrapWidth_ = contentWidth;
    TextShaper shaper(font_);
    block_ = shaper.layout(fromWx(rawText_), contentWidth);
  }

  void updateBounds() {
    const int bestHeight = block_.height + padding_.top + padding_.bottom;
    const int minW = fixedWidth_ > 0 ? fixedWidth_ : minWidthFloor_;
    const int minH =
        fixedHeight_ > 0 ? fixedHeight_ : std::max(minHeightFloor_, bestHeight);
    SetMinSize(wxSize(minW > 0 ? minW : -1, minH > 0 ? minH : -1));
    if (fixedWidth_ > 0 || fixedHeight_ > 0)
      SetMaxSize(wxSize(fixedWidth_ > 0 ? fixedWidth_ : -1,
                        fixedHeight_ > 0 ? fixedHeight_ : -1));
    else
      SetMaxSize(wxDefaultSize);
    InvalidateBestSize();
  }

  void OnSize(wxSizeEvent& event) {
    event.Skip();
    if (adjusting_)
      return;
    int available = fixedWidth_ > 0 ? fixedWidth_ : GetClientSize().x;
    if (available <= 0)
      return;
    const int contentWidth =
        std::max(1, available - padding_.left - padding_.right);
    if (contentWidth == wrapWidth_)
      return;
    wrapWidth_ = contentWidth;
    relayout();
    updateBounds();
    if (wxWindow* parent = GetParent()) {
      adjusting_ = true;
      parent->Layout();
      adjusting_ = false;
    }
  }

  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetFont(font_);
      dc.SetTextForeground(textColor_);
      for (std::size_t i = 0; i < block_.lines.size(); ++i)
        dc.DrawText(block_.lines[i], padding_.left,
                    padding_.top + static_cast<int>(i) * block_.lineHeight);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    fillRounded(*gc, 0.0, 0.0, size.x, size.y, radius_, background_,
                borderWidth_ > 0, border_, borderWidth_);
    drawBlock(*gc, block_, font_, textColor_, padding_.left, padding_.top);
  }

  wxString rawText_;
  wxFont font_;
  wxColour outer_ = *wxWHITE;
  wxColour background_ = *wxWHITE;
  wxColour border_ = *wxBLACK;
  wxColour textColor_ = *wxBLACK;
  int borderWidth_ = 1;
  int radius_ = 6;
  TextBlock block_;
  EdgeInsets padding_{};
  int minWidthFloor_ = 0;
  int minHeightFloor_ = 0;
  int fixedWidth_ = 0;
  int fixedHeight_ = 0;
  int wrapWidth_ = -1;
  bool adjusting_ = false;
};

class BadgeControl final : public Canvas {
 public:
  explicit BadgeControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &BadgeControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    text_ = toWx(node.text);
    font_ = makeFont(theme.fontSmall, true);
    const VariantColors colors = variantColors(theme, node.variant);
    outer_ = inheritedBackground;
    background_ = enabled_
                      ? colors.base
                      : parseColor(theme.disabledBackground.hex(), colors.base);
    textColor_ = enabled_
                     ? colors.contrast
                     : parseColor(theme.disabledText.hex(), colors.contrast);
    if (!node.modifier.backgroundColor.empty())
      background_ = parseColor(node.modifier.backgroundColor, background_);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
    if (!enabled_) {
      background_ = parseColor(theme.disabledBackground.hex(), background_);
      textColor_ = parseColor(theme.disabledText.hex(), textColor_);
    }
    padding_ = node.modifier.paddingValue;
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    SetName(text_);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    TextShaper shaper(font_);
    const wxSize text = shaper.measure(text_);
    return wxSize(text.x + 18 + padding_.left + padding_.right,
                  std::max(22, text.y + 8) + padding_.top + padding_.bottom);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetFont(font_);
      dc.SetTextForeground(textColor_);
      const wxSize text = dc.GetTextExtent(text_);
      dc.DrawText(text_, padding_.left + 9, (size.y - text.y) / 2);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    const double x = padding_.left;
    const double y = padding_.top;
    const double w = size.x - padding_.left - padding_.right;
    const double h = size.y - padding_.top - padding_.bottom;
    fillRounded(*gc, x, y, w, h, h / 2.0, background_, false, background_, 0.0);
    drawCenteredText(*gc, text_, font_, textColor_, x, y, w, h);
  }

  wxString text_;
  wxFont font_;
  wxColour outer_ = *wxWHITE;
  wxColour background_ = *wxBLACK;
  wxColour textColor_ = *wxWHITE;
  EdgeInsets padding_{};
};

class DividerControl final : public Canvas {
 public:
  explicit DividerControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &DividerControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    outer_ = inheritedBackground;
    line_ = parseColor(theme.border.hex(), *wxBLACK);
    if (!node.modifier.backgroundColor.empty())
      line_ = parseColor(node.modifier.backgroundColor, line_);
    if (!node.modifier.borderColor.empty())
      line_ = parseColor(node.modifier.borderColor, line_);
    padding_ = node.modifier.paddingValue;
    addWindowConstraint(this, node.modifier);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(std::max(1, padding_.left + padding_.right),
                  std::max(1, padding_.top + padding_.bottom + 1));
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetPen(wxPen(line_, 1));
      const int y = size.y / 2;
      dc.DrawLine(padding_.left, y, size.x - padding_.right, y);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    gc->SetPen(wxPen(line_, 1));
    const double y = std::max(0, size.y / 2) + 0.5;
    gc->StrokeLine(static_cast<double>(padding_.left), y,
                   static_cast<double>(size.x - padding_.right), y);
  }

  wxColour outer_ = *wxWHITE;
  wxColour line_ = *wxBLACK;
  EdgeInsets padding_{};
};

class SpacerControl final : public Canvas {
 public:
  explicit SpacerControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &SpacerControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme&,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    background_ =
        node.modifier.backgroundColor.empty()
            ? inheritedBackground
            : parseColor(node.modifier.backgroundColor, inheritedBackground);
    addWindowConstraint(this, node.modifier);
    Refresh();
  }

  wxSize DoGetBestSize() const override { return wxSize(0, 0); }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    if (!size.x || !size.y)
      return;
    dc.SetBackground(wxBrush(background_));
    dc.Clear();
  }

  wxColour background_ = *wxWHITE;
};

class ProgressControl final : public Canvas {
 public:
  explicit ProgressControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &ProgressControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    outer_ = inheritedBackground;
    track_ = parseColor(theme.surfaceAlt.hex(), *wxLIGHT_GREY);
    if (!node.modifier.backgroundColor.empty())
      track_ = parseColor(node.modifier.backgroundColor, track_);
    VariantColors colors = variantColors(theme, node.variant);
    fill_ = enabled_ ? colors.base
                     : parseColor(theme.disabledText.hex(), colors.base);
    if (!node.modifier.foregroundColor.empty())
      fill_ = parseColor(node.modifier.foregroundColor, fill_);
    maximum_ = std::max(1, node.progressMax);
    value_ = std::max(0, std::min(node.progress, maximum_));
    padding_ = node.modifier.paddingValue;
    addWindowConstraint(this, node.modifier);
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    return wxSize(180 + padding_.left + padding_.right,
                  16 + padding_.top + padding_.bottom);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    const double x = padding_.left;
    const double y = padding_.top;
    const double w = std::max(0, size.x - padding_.left - padding_.right);
    const double h = std::max(0, size.y - padding_.top - padding_.bottom);
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      dc.SetPen(*wxTRANSPARENT_PEN);
      dc.SetBrush(wxBrush(track_));
      dc.DrawRoundedRectangle(static_cast<int>(x), static_cast<int>(y),
                              static_cast<int>(w), static_cast<int>(h),
                              static_cast<int>(std::min(h / 2.0, 8.0)));
      const double ratio =
          static_cast<double>(value_) / static_cast<double>(maximum_);
      dc.SetBrush(wxBrush(fill_));
      dc.DrawRoundedRectangle(static_cast<int>(x), static_cast<int>(y),
                              static_cast<int>(w * ratio), static_cast<int>(h),
                              static_cast<int>(std::min(h / 2.0, 8.0)));
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    fillRounded(*gc, x, y, w, h, h / 2.0, track_, false, track_, 0.0);
    const double ratio =
        static_cast<double>(value_) / static_cast<double>(maximum_);
    const double progressWidth = w * ratio;
    if (progressWidth > 0.0)
      fillRounded(*gc, x, y, progressWidth, h,
                  std::min(h / 2.0, progressWidth / 2.0), fill_, false, fill_,
                  0.0);
  }

  wxColour outer_ = *wxWHITE;
  wxColour track_ = *wxLIGHT_GREY;
  wxColour fill_ = *wxBLUE;
  int value_ = 0;
  int maximum_ = 100;
  EdgeInsets padding_{};
};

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
            ? 10
            : (node.buttonSize == ButtonSize::Large ? 18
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
        buttonHeight_ + 4 + padding_.top + padding_.bottom);
  }

 private:
  void colors(wxColour& fill, wxColour& border, wxColour& text) const {
    const wxColour customBase =
        modifierBackground_.empty()
            ? palette_.base
            : parseColor(fromWx(modifierBackground_), palette_.base);
    if (!outline_) {
      fill = customBase;
      border = customBase;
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
                   ? palette_.base
                   : parseColor(fromWx(modifierBorder_), palette_.base);
      text = modifierForeground_.empty()
                 ? palette_.base
                 : parseColor(fromWx(modifierForeground_), palette_.base);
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
      const wxColour disabled = parseColor("#e9ecef", outer_);
      const wxColour disabledText = parseColor("#adb5bd", outer_);
      if (outline_) {
        fill = outer_;
        border = mixColor(border, outer_, 0.45);
        text = mixColor(text, outer_, 0.45);
      } else {
        fill = mixColor(customBase, disabled, 0.5);
        border = fill;
        text = disabledText;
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
  EdgeInsets padding_{};
};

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
    return wxSize(18 + pad + text.x + padding_.left + padding_.right,
                  std::max(24, text.y + 12) + padding_.top + padding_.bottom);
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
      const int boxY = (size.y - 18) / 2;
      dc.SetPen(wxPen(checked_ ? checkedColor_ : inputBorder_, 1));
      dc.SetBrush(wxBrush(checked_ ? checkedColor_ : inputBackground_));
      dc.DrawRoundedRectangle(padding_.left + 1, boxY, 18, 18, radius_);
      dc.SetFont(font_);
      dc.SetTextForeground(textColor_);
      const int textX = padding_.left + 18 + (text_.empty() ? 0 : 10);
      dc.DrawText(text_, textX, (size.y - dc.GetTextExtent(text_).y) / 2);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    const double boxSize = 18.0;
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
            : (enabled_ ? inputBackground_ : parseColor("#e9ecef", outer_));
    const wxColour boxBorder =
        checked_ ? boxFill
                 : (enabled_ ? inputBorder_ : parseColor("#dee2e6", outer_));
    fillRounded(*gc, boxX, boxY, boxSize, boxSize, radius_, boxFill, true,
                boxBorder, 1.0);
    if (checked_) {
      wxGraphicsPath path = gc->CreatePath();
      path.MoveToPoint(boxX + 4.3, boxY + 9.3);
      path.AddLineToPoint(boxX + 7.8, boxY + 12.8);
      path.AddLineToPoint(boxX + 13.8, boxY + 5.4);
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
  EdgeInsets padding_{};
};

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

// The surrounding Compose control paints the focus ring. Keep the native
// editor for keyboard focus, selection, clipboard and input methods.
class EmbeddedTextEditor final : public wxTextCtrl {
 public:
  explicit EmbeddedTextEditor(wxWindow* parent, long style = 0)
      : wxTextCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition,
                   wxDefaultSize, wxBORDER_NONE | style) {
#ifdef __WXGTK3__
    // GTK themes can draw an inset shadow even with wxBORDER_NONE.
    GTKApplyCssStyle("* { border: none; box-shadow: none; outline: none; }");
#endif
  }
};

#include "DrawingControl.inc"
#include "OpenGLControl.inc"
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
    SetForegroundColour(parseColor(t.bodyText.hex(), *wxBLACK));
    SetBackgroundColour(parseColor(t.inputBackground.hex(), *wxWHITE));
    changed = n.onSelectionChange;
  }
};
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
                  (multiline_ ? 110 : theme_.controlHeight) + padding_.top +
                      padding_.bottom);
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
    const int horizontal = ring + std::max(6, borderWidth_) +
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

struct TableModel {
  wxFont headerFont;
  wxFont bodyFont;
  wxColour outer = *wxWHITE;
  wxColour headerBackground = *wxLIGHT_GREY;
  wxColour headerText = *wxBLACK;
  wxColour bodyBackground = *wxWHITE;
  wxColour stripeBackground = *wxWHITE;
  bool hasStripe = false;
  wxColour rowText = *wxBLACK;
  wxColour border = *wxLIGHT_GREY;
  wxColour selectedBackground = *wxBLUE;
  wxColour selectedText = *wxWHITE;
  wxColour disabledText = *wxLIGHT_GREY;
  std::vector<wxString> headers;
  std::vector<std::vector<wxString>> rows;
  std::vector<int> widths;
  int headerHeight = 38;
  int rowHeight = 36;
  int selectedRow = -1;
  bool multiSelect = false;
  std::vector<int> selectedRows;
  bool enabled = true;
};

class TableHeaderControl final : public wxControl {
 public:
  TableHeaderControl(wxWindow* parent, TableModel* model)
      : wxControl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                  wxBORDER_NONE | wxWANTS_CHARS),
        model_(model) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    Bind(wxEVT_PAINT, &TableHeaderControl::OnPaint, this);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(model_->headerBackground));
      dc.Clear();
      dc.SetFont(model_->headerFont);
      dc.SetTextForeground(model_->headerText);
    } else {
      fillRect(*gc, size.x, size.y, model_->headerBackground);
      gc->SetFont(model_->headerFont, model_->headerText);
    }
    int x = 0;
    for (std::size_t col = 0; col < model_->headers.size(); ++col) {
      const int width = col < model_->widths.size() ? model_->widths[col] : 0;
      if (width <= 0)
        continue;
      const wxRect cell(x, 0, width, size.y);
      if (!gc) {
        dc.SetClippingRegion(cell);
        const wxSize extent = dc.GetTextExtent(model_->headers[col]);
        dc.DrawText(model_->headers[col], cell.x + 12,
                    cell.y + (cell.height - extent.y) / 2);
        dc.DestroyClippingRegion();
      } else {
        gc->Clip(cell.x, cell.y, cell.width, cell.height);
        double tw = 0.0;
        double th = 0.0;
        gc->GetTextExtent(model_->headers[col], &tw, &th);
        gc->DrawText(model_->headers[col], cell.x + 12.0,
                     cell.y + (cell.height - th) / 2.0);
        gc->ResetClip();
      }
      x += width;
    }
    if (!gc) {
      dc.SetPen(wxPen(model_->border, 1));
      dc.DrawLine(0, size.y - 1, size.x, size.y - 1);
    } else {
      gc->SetPen(wxPen(model_->border, 1));
      gc->StrokeLine(0.0, size.y - 0.5, static_cast<double>(size.x),
                     size.y - 0.5);
    }
  }

  TableModel* model_;
};

class TableBodyControl final : public wxVListBox {
 public:
  TableBodyControl(wxWindow* parent, TableModel* model)
      : wxVListBox(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                   wxBORDER_NONE),
        model_(model) {
    Bind(wxEVT_LISTBOX, &TableBodyControl::OnListBox, this);
    Bind(wxEVT_LISTBOX_DCLICK, &TableBodyControl::OnDClick, this);
    Bind(wxEVT_LEFT_UP, &TableBodyControl::OnLeftUp, this);
  }

  std::function<void(int)> onSelect;
  std::function<void(int)> onActivate;
  std::function<void(const std::vector<int>&)> onSelectionChanged;

 private:
  wxCoord OnMeasureItem(size_t) const override { return model_->rowHeight; }

  bool isSelected(int row) const {
    if (model_->multiSelect)
      return std::find(model_->selectedRows.begin(), model_->selectedRows.end(),
                       row) != model_->selectedRows.end();
    return row == model_->selectedRow;
  }

  void OnDrawBackground(wxDC& dc, const wxRect& rect, size_t n) const override {
    const bool selected = isSelected(static_cast<int>(n));
    dc.SetPen(*wxTRANSPARENT_PEN);
    const wxColour rowBackground = (model_->hasStripe && (n % 2) == 1)
                                       ? model_->stripeBackground
                                       : model_->bodyBackground;
    dc.SetBrush(wxBrush(selected ? model_->selectedBackground : rowBackground));
    dc.DrawRectangle(rect);
  }

  void OnDrawItem(wxDC& dc, const wxRect& rect, size_t n) const override {
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush((model_->hasStripe && (n % 2) == 1)
                            ? model_->stripeBackground
                            : model_->bodyBackground));
    if (n >= model_->rows.size())
      return;
    const auto& row = model_->rows[n];
    const bool selected = isSelected(static_cast<int>(n));
    const wxColour textColor =
        selected ? model_->selectedText
                 : (model_->enabled ? model_->rowText : model_->disabledText);
    dc.SetFont(model_->bodyFont);
    dc.SetTextForeground(textColor);
    int x = rect.x;
    for (std::size_t col = 0; col < model_->headers.size(); ++col) {
      const int width = col < model_->widths.size() ? model_->widths[col] : 0;
      if (width <= 0)
        continue;
      const wxRect cell(x, rect.y, width, rect.height);
      dc.SetClippingRegion(cell);
      const wxString text = col < row.size() ? row[col] : wxString();
      const wxSize extent = dc.GetTextExtent(text);
      dc.DrawText(text, cell.x + 12, cell.y + (cell.height - extent.y) / 2);
      dc.DestroyClippingRegion();
      x += width;
    }
    dc.SetPen(wxPen(model_->border, 1));
    dc.DrawLine(rect.x, rect.GetBottom(), rect.GetRight() + 1,
                rect.GetBottom());
  }

  void OnListBox(wxCommandEvent& event) {
    event.Skip();
    if (!model_->enabled || model_->multiSelect)
      return;
    const int selection = event.GetSelection();
    auto callback = onSelect;
    if (callback)
      callback(selection);
  }

  void OnLeftUp(wxMouseEvent& event) {
    event.Skip();
    if (!model_->enabled || !model_->multiSelect)
      return;
    const int row = VirtualHitTest(event.GetY());
    if (row < 0 || row >= static_cast<int>(model_->rows.size()))
      return;
    auto& selected = model_->selectedRows;
    auto found = std::find(selected.begin(), selected.end(), row);
    if (found == selected.end())
      selected.push_back(row);
    else
      selected.erase(found);
    Refresh();
    auto selectionChanged = onSelectionChanged;
    auto callback = onSelect;
    if (selectionChanged)
      selectionChanged(selected);
    if (callback)
      callback(row);
  }

  void OnDClick(wxCommandEvent& event) {
    event.Skip();
    if (!model_->enabled)
      return;
    const int row = event.GetSelection();
    if (row < 0 || row >= static_cast<int>(model_->rows.size()))
      return;
    auto activate = onActivate;
    if (activate)
      activate(row);
  }

  TableModel* model_;
};

class TableControl final : public wxPanel {
 public:
  explicit TableControl(wxWindow* parent)
      : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                wxBORDER_NONE | wxTAB_TRAVERSAL) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    header_ = new TableHeaderControl(this, &model_);
    body_ = new TableBodyControl(this, &model_);
    header_->SetMinSize(wxSize(-1, model_.headerHeight));
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(header_, 0, wxEXPAND);
    sizer->Add(body_, 1, wxEXPAND);
    SetSizer(sizer);
    Bind(wxEVT_PAINT, &TableControl::OnPaint, this);
    Bind(wxEVT_SIZE, &TableControl::OnSize, this);
  }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground, bool enabled) {
    model_.enabled = enabled;
    body_->onSelect = node.onRowSelected;
    body_->onActivate = node.onRowActivated;
    body_->onSelectionChanged = node.onSelectionChanged;
    model_.multiSelect = node.multiSelect;
    model_.selectedRows = node.selectedRows;
    model_.outer = inheritedBackground;
    model_.headerBackground = parseColor(theme.surfaceAlt.hex(), *wxLIGHT_GREY);
    model_.headerText = parseColor(theme.mutedText.hex(), *wxBLACK);
    model_.bodyBackground = parseColor(theme.surface.hex(), *wxWHITE);
    model_.rowText = parseColor(theme.bodyText.hex(), *wxBLACK);
    model_.border = parseColor(theme.border.hex(), *wxLIGHT_GREY);
    const VariantColors primary = variantColors(theme, Variant::Primary);
    model_.selectedBackground = primary.subtleBackground;
    model_.selectedText = parseColor(theme.bodyText.hex(), *wxBLACK);
    model_.disabledText =
        parseColor(theme.disabledText.hex(), wxColour(108, 117, 125));
    if (!node.modifier.backgroundColor.empty()) {
      model_.bodyBackground =
          parseColor(node.modifier.backgroundColor, model_.bodyBackground);
    }
    if (!node.modifier.borderColor.empty())
      model_.border = parseColor(node.modifier.borderColor, model_.border);
    if (!node.modifier.foregroundColor.empty())
      model_.rowText =
          parseColor(node.modifier.foregroundColor, model_.rowText);
    model_.hasStripe = !node.modifier.stripeColor.empty();
    model_.stripeBackground =
        model_.hasStripe
            ? parseColor(node.modifier.stripeColor, model_.bodyBackground)
            : model_.bodyBackground;
    model_.headerFont = makeFont(theme.fontSmall, true);
    model_.bodyFont = makeFont(theme.fontBody, false);
    model_.headerHeight = 38;
    model_.rowHeight = 36;

    std::vector<std::vector<wxString>> rows;
    rows.reserve(node.rows.size());
    std::size_t columns = node.headers.size();
    for (const auto& sourceRow : node.rows) {
      std::vector<wxString> converted;
      converted.reserve(sourceRow.size());
      for (const std::string& cell : sourceRow)
        converted.push_back(toWx(cell));
      columns = std::max(columns, converted.size());
      rows.push_back(std::move(converted));
    }
    columns = std::max<std::size_t>(1, columns);
    model_.headers.clear();
    model_.headers.reserve(columns);
    for (std::size_t col = 0; col < columns; ++col)
      model_.headers.push_back(
          col < node.headers.size() ? toWx(node.headers[col]) : wxString());
    for (auto& row : rows)
      row.resize(columns);
    model_.rows = std::move(rows);
    model_.selectedRow = node.selectedRow;
    body_->SetItemCount(model_.rows.size());
    if (!model_.multiSelect && model_.selectedRow >= 0 &&
        model_.selectedRow < static_cast<int>(model_.rows.size()))
      body_->SetSelection(model_.selectedRow);
    else
      body_->SetSelection(wxNOT_FOUND);
    body_->SetBackgroundColour(model_.bodyBackground);
    body_->Refresh();
    header_->Refresh();
    addWindowConstraint(this, node.modifier);
    recalcWidths(GetClientSize().x);
    InvalidateBestSize();
    Layout();
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    int width = 0;
    for (int columnWidth : model_.widths)
      width += columnWidth;
    const std::size_t shownRows =
        model_.rows.empty() ? 1 : std::min<std::size_t>(model_.rows.size(), 8);
    return wxSize(
        std::max(240, width),
        model_.headerHeight + static_cast<int>(shownRows) * model_.rowHeight);
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    dc.SetBackground(wxBrush(model_.outer));
    dc.Clear();
    (void)size;
  }

  void OnSize(wxSizeEvent& event) {
    event.Skip();
    const int width = event.GetSize().x;
    if (width <= 0)
      return;
    recalcWidths(width);
    header_->Refresh();
    body_->Refresh();
  }

  void recalcWidths(int availableWidth) {
    const std::size_t columns = model_.headers.size();
    if (columns == 0)
      return;
    TextShaper headerShaper(model_.headerFont);
    TextShaper bodyShaper(model_.bodyFont);
    std::vector<int> weights(columns, 70);
    long long totalWeight = 0;
    for (std::size_t col = 0; col < columns; ++col) {
      int weight =
          std::max(70, headerShaper.measure(model_.headers[col]).x + 28);
      for (const auto& row : model_.rows)
        weight = std::max(weight, bodyShaper.measure(row[col]).x + 28);
      weights[col] = weight;
      totalWeight += weight;
    }
    const int target =
        availableWidth > 0 ? availableWidth : static_cast<int>(totalWeight);
    model_.widths.assign(columns, 40);
    int used = 0;
    for (std::size_t col = 0; col < columns; ++col) {
      const int width =
          std::max(40, static_cast<int>(static_cast<long long>(target) *
                                        weights[col] / totalWeight));
      model_.widths[col] = width;
      used += width;
    }
    int remainder = target - used;
    for (std::size_t col = 0; remainder != 0 && columns > 0;
         col = (col + 1) % columns) {
      if (remainder > 0) {
        ++model_.widths[col];
        --remainder;
      } else if (model_.widths[col] > 40) {
        --model_.widths[col];
        ++remainder;
      } else {
        bool canShrink = false;
        for (int width : model_.widths) {
          if (width > 40) {
            canShrink = true;
            break;
          }
        }
        if (!canShrink)
          break;
      }
    }
  }

  TableModel model_;
  TableHeaderControl* header_ = nullptr;
  TableBodyControl* body_ = nullptr;
};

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
    activeBackground_ = variantColors(theme, Variant::Primary).subtleBackground;
    activeText_ = variantColors(theme, Variant::Primary).base;
    textColor_ = parseColor(theme.mutedText.hex(), *wxBLACK);
    borderColor_ = parseColor(theme.border.hex(), *wxLIGHT_GREY);
    if (!node.modifier.foregroundColor.empty())
      textColor_ = parseColor(node.modifier.foregroundColor, textColor_);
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
      width += std::max(64, shaper.measure(label).x + 28);
    return wxSize(std::max(120, width), 38 + padding_.top + padding_.bottom);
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
        fillRounded(*gc, x, top, tabWidth - 4.0, height, 6.0, activeBackground_,
                    true, borderColor_, 1.0);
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
    return std::max(64, shaper.measure(label).x + 28);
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
};

class ImageControl final : public Canvas {
 public:
  explicit ImageControl(wxWindow* parent) : Canvas(parent) {
    Bind(wxEVT_PAINT, &ImageControl::OnPaint, this);
  }

  void apply(const Node& node, const Theme&,
             const wxColour& inheritedBackground, bool enabled) {
    enabled_ = enabled;
    outer_ = inheritedBackground;
    bitmap_ = wxBitmap();
    if (!node.binary.empty()) {
      wxMemoryInputStream stream(node.binary.data(), node.binary.size());
      wxImage image;
      if (image.LoadFile(stream, wxBITMAP_TYPE_ANY) && image.IsOk()) {
        if (!image.HasAlpha())
          image.InitAlpha();
        bitmap_ = wxBitmap(image);
      }
    }
    requestedWidth_ =
        node.imageWidth > 0 ? node.imageWidth : node.modifier.widthPx;
    requestedHeight_ =
        node.imageHeight > 0 ? node.imageHeight : node.modifier.heightPx;
    if (bitmap_.IsOk() && requestedWidth_ <= 0 && requestedHeight_ <= 0) {
      requestedWidth_ = std::min(bitmap_.GetWidth(), 512);
      requestedHeight_ = std::max(1, bitmap_.GetHeight() * requestedWidth_ /
                                         std::max(1, bitmap_.GetWidth()));
    }
    addWindowConstraint(this, node.modifier);
    InvalidateBestSize();
    Refresh();
  }

  wxSize DoGetBestSize() const override {
    if (bitmap_.IsOk())
      return wxSize(
          requestedWidth_ > 0 ? requestedWidth_ : bitmap_.GetWidth(),
          requestedHeight_ > 0 ? requestedHeight_ : bitmap_.GetHeight());
    return wxSize(std::max(24, requestedWidth_),
                  std::max(24, requestedHeight_));
  }

 private:
  void OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    const wxSize size = GetClientSize();
    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) {
      dc.SetBackground(wxBrush(outer_));
      dc.Clear();
      if (bitmap_.IsOk())
        dc.DrawBitmap(bitmap_, 0, 0, true);
      return;
    }
    fillRect(*gc, size.x, size.y, outer_);
    if (!bitmap_.IsOk() || size.x <= 0 || size.y <= 0)
      return;
    const double scale =
        std::min(static_cast<double>(size.x) / bitmap_.GetWidth(),
                 static_cast<double>(size.y) / bitmap_.GetHeight());
    const double w = bitmap_.GetWidth() * scale;
    const double h = bitmap_.GetHeight() * scale;
    gc->DrawBitmap(bitmap_, (size.x - w) / 2.0, (size.y - h) / 2.0, w, h);
  }

  wxBitmap bitmap_;
  wxColour outer_ = *wxWHITE;
  int requestedWidth_ = 0;
  int requestedHeight_ = 0;
};

std::unique_ptr<Element> createElement(wxWindow* parent, NodeKind kind,
                                       bool root, bool rootScroll = true);

template <class Control>
class LeafElement final : public Element {
 public:
  LeafElement(wxWindow* parent, NodeKind kind)
      : Element(kind), control_(new Control(parent)) {}
  ~LeafElement() override {
    if (control_) {
      wxWindow* window = control_;
      control_ = nullptr;
      if (!window->IsBeingDeleted())
        window->Destroy();
    }
  }

  wxWindow* outerWindow() override { return control_; }
  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground) override {
    control_->apply(node, theme, inheritedBackground, enabled);
  }

 private:
  Control* control_ = nullptr;
};

struct LayoutParams {
  int proportion = 0;
  int flags = 0;
};

bool expandsInColumn(NodeKind kind) {
  switch (kind) {
    case NodeKind::Column:
    case NodeKind::Row:
    case NodeKind::Card:
    case NodeKind::Container:
    case NodeKind::Scroll:
    case NodeKind::Text:
    case NodeKind::TextField:
    case NodeKind::IntegerField:
    case NodeKind::Drawing:
    case NodeKind::OpenGL:
    case NodeKind::Choice:
    case NodeKind::Divider:
    case NodeKind::Alert:
    case NodeKind::ProgressBar:
    case NodeKind::Table:
    case NodeKind::Tabs:
      return true;
    default:
      return false;
  }
}

LayoutParams layoutParams(const Node& child, bool parentIsRow) {
  const Modifier& modifier = child.modifier;
  LayoutParams result;
  if (parentIsRow) {
    result.proportion = modifier.weightValue > 0 ? modifier.weightValue
                                                 : (modifier.fillWidth ? 1 : 0);
    if (modifier.fillHeight ||
        (modifier.weightValue > 0 &&
         (child.kind == NodeKind::Column || child.kind == NodeKind::Row ||
          child.kind == NodeKind::Card || child.kind == NodeKind::Container ||
          child.kind == NodeKind::Scroll || child.kind == NodeKind::Table ||
          child.kind == NodeKind::OpenGL)))
      result.flags |= wxEXPAND;
    else
      result.flags |= wxALIGN_CENTER_VERTICAL;
  } else {
    // A vertical sizer allocates surplus height through proportion,
    // not wxEXPAND (which only controls the cross axis).
    result.proportion = modifier.weightValue > 0
                            ? modifier.weightValue
                            : (modifier.fillHeight ? 1 : 0);
    const bool expand = modifier.fillWidth ||
                        (modifier.widthPx <= 0 && expandsInColumn(child.kind));
    if (expand)
      result.flags |= wxEXPAND;
  }
  return result;
}

class ContainerElement final : public Element {
 public:
  ContainerElement(wxWindow* parent, NodeKind kind, bool root,
                   bool rootScroll = true)
      : Element(kind), root_(root) {
    if ((root_ && rootScroll) || kind == NodeKind::Scroll) {
      viewport_ = new wxScrolledWindow(
          parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
          wxBORDER_NONE | wxTAB_TRAVERSAL | wxVSCROLL);
      viewport_->SetScrollRate(0, 16);
      viewport_->SetBackgroundColour(*wxWHITE);
      panel_ = new StyledPanel(viewport_);
      auto* outerSizer = new wxBoxSizer(wxVERTICAL);
      outerSizer->Add(panel_, 1, wxEXPAND);
      viewport_->SetSizer(outerSizer);
      wxScrolledWindow* view = viewport_;
      viewport_->Bind(wxEVT_SIZE, [view](wxSizeEvent& event) {
        event.Skip();
        if (view) {
          view->Layout();
          view->FitInside();
        }
      });
    } else {
      panel_ = new StyledPanel(parent);
    }
    sizer_ = new wxBoxSizer(kind == NodeKind::Row ? wxHORIZONTAL : wxVERTICAL);
    panel_->setContentSizer(sizer_);
    panel_->SetSizer(sizer_);
  }

  ~ContainerElement() override {
    children_.clear();
    if (viewport_) {
      if (!viewport_->IsBeingDeleted())
        viewport_->Destroy();
    } else if (panel_ && !panel_->IsBeingDeleted()) {
      panel_->Destroy();
    }
    panel_ = nullptr;
    viewport_ = nullptr;
  }

  wxWindow* outerWindow() override {
    return viewport_ ? static_cast<wxWindow*>(viewport_) : panel_;
  }
  wxWindow* contentWindow() override { return panel_; }
  bool isContainer() const override { return true; }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground) override {
    wxColour outer = inheritedBackground;
    wxColour fill =
        node.modifier.backgroundColor.empty()
            ? inheritedBackground
            : parseColor(node.modifier.backgroundColor, inheritedBackground);
    wxColour border = parseColor(theme.border.hex(), *wxLIGHT_GREY);
    int borderWidth = 0;
    int radius = std::max(0, node.modifier.radiusPx);
    EdgeInsets padding = node.modifier.paddingValue;

    switch (kind) {
      case NodeKind::Card:
        if (node.modifier.backgroundColor.empty())
          fill = parseColor(theme.surface.hex(), inheritedBackground);
        border = node.modifier.borderColor.empty()
                     ? parseColor(theme.border.hex(), border)
                     : parseColor(node.modifier.borderColor, border);
        borderWidth =
            node.modifier.borderWidthPx >= 0 ? node.modifier.borderWidthPx : 1;
        if (node.modifier.radiusPx < 0)
          radius = theme.radiusLarge;
        if (!node.modifier.hasPadding)
          padding = EdgeInsets{16, 16, 16, 16};
        break;
      case NodeKind::Column:
      case NodeKind::Row:
      case NodeKind::Container:
      case NodeKind::Scroll:
        if (!node.modifier.borderColor.empty()) {
          border = parseColor(node.modifier.borderColor, border);
          borderWidth = node.modifier.borderWidthPx >= 0
                            ? node.modifier.borderWidthPx
                            : 1;
        } else if (node.modifier.borderWidthPx > 0) {
          borderWidth = node.modifier.borderWidthPx;
        }
        break;
      default:
        break;
    }

    if (root_) {
      outer = parseColor(theme.bodyBackground.hex(), *wxWHITE);
      if (node.modifier.backgroundColor.empty() && !viewport_)
        fill = outer;
      if (viewport_)
        viewport_->SetBackgroundColour(outer);
    } else if (viewport_) {
      viewport_->SetBackgroundColour(outer);
      viewport_->SetScrollRate(0, 16);
    }
    panel_->setStyle(outer, fill, border, borderWidth, radius);
    contentPadding_ = padding;
    contentBorder_ = borderWidth;
    syncChildren(node, fill, theme);

    if (!root_) {
      if (viewport_) {
        addWindowConstraint(viewport_, node.modifier);
        viewport_->SetMinSize(wxSize(
            std::max(80, node.modifier.widthPx > 0 ? node.modifier.widthPx
                         : node.modifier.minWidthPx > 0
                             ? node.modifier.minWidthPx
                             : 80),
            std::max(60, node.modifier.heightPx > 0 ? node.modifier.heightPx
                         : node.modifier.minHeightPx > 0
                             ? node.modifier.minHeightPx
                             : 60)));
      } else {
        addWindowConstraint(panel_, node.modifier);
      }
    }

    panel_->InvalidateBestSize();
    panel_->Layout();
    if (viewport_) {
      viewport_->FitInside();
      viewport_->Layout();
    }
  }

 private:
  void syncChildren(const Node& node, const wxColour& inheritedBackground,
                    const Theme& theme) {
    std::vector<std::unique_ptr<Element>> old = std::move(children_);
    children_.clear();

    std::vector<bool> used(old.size(), false);
    std::map<std::string, std::size_t> keyed;
    for (std::size_t i = 0; i < old.size(); ++i) {
      if (!old[i]->key.empty())
        keyed.emplace(old[i]->key, i);
    }

    std::vector<std::unique_ptr<Element>> next;
    next.reserve(node.children.size());
    for (std::size_t i = 0; i < node.children.size(); ++i) {
      const Node& childNode = node.children[i];
      int match = -1;
      if (!childNode.key.empty()) {
        auto found = keyed.find(childNode.key);
        if (found != keyed.end() && !used[found->second] &&
            old[found->second]->kind == childNode.kind) {
          match = static_cast<int>(found->second);
          used[found->second] = true;
        }
      } else if (i < old.size() && !used[i] && old[i]->key.empty() &&
                 old[i]->kind == childNode.kind) {
        match = static_cast<int>(i);
        used[i] = true;
      } else {
        for (std::size_t j = 0; j < old.size(); ++j) {
          if (!used[j] && old[j]->key.empty() &&
              old[j]->kind == childNode.kind) {
            match = static_cast<int>(j);
            used[j] = true;
            break;
          }
        }
      }
      if (match >= 0) {
        next.push_back(std::move(old[static_cast<std::size_t>(match)]));
      } else {
        next.push_back(createElement(panel_, childNode.kind, false));
      }
      next.back()->update(childNode, theme, inheritedBackground, enabled);
    }

    sizer_->Clear(false);
    old.clear();
    children_ = std::move(next);
    rebuildSizer(node);
  }

  void rebuildSizer(const Node& node) {
    sizer_->Clear(false);
    const bool isRow = kind == NodeKind::Row;
    const int gap = std::max(0, node.modifier.gapPx);
    const int left = contentPadding_.left + contentBorder_;
    const int right = contentPadding_.right + contentBorder_;
    const int top = contentPadding_.top + contentBorder_;
    const int bottom = contentPadding_.bottom + contentBorder_;

    if (!isRow) {
      if (top > 0)
        sizer_->Add(0, top, 0);
    } else {
      if (left > 0)
        sizer_->Add(left, 0, 0);
    }

    for (std::size_t i = 0; i < children_.size(); ++i) {
      if (i > 0 && gap > 0) {
        if (isRow)
          sizer_->Add(gap, 0, 0);
        else
          sizer_->Add(0, gap, 0);
      }
      LayoutParams params = layoutParams(node.children[i], isRow);
      int border = 0;
      if (!isRow) {
        const int horizontal = std::max(left, right);
        if (horizontal > 0) {
          params.flags |= wxLEFT | wxRIGHT;
          border = horizontal;
        }
      } else {
        const int vertical = std::max(top, bottom);
        if (vertical > 0) {
          params.flags |= wxTOP | wxBOTTOM;
          border = vertical;
        }
      }
      sizer_->Add(children_[i]->outerWindow(), params.proportion, params.flags,
                  border);
    }

    if (!isRow) {
      if (bottom > 0)
        sizer_->Add(0, bottom, 0);
    } else {
      if (right > 0)
        sizer_->Add(right, 0, 0);
    }
    panel_->Layout();
  }

  bool root_ = false;
  wxScrolledWindow* viewport_ = nullptr;
  StyledPanel* panel_ = nullptr;
  wxBoxSizer* sizer_ = nullptr;
  std::vector<std::unique_ptr<Element>> children_;
  EdgeInsets contentPadding_{};
  int contentBorder_ = 0;
};

std::unique_ptr<Element> createElement(wxWindow* parent, NodeKind kind,
                                       bool root, bool rootScroll) {
  switch (kind) {
    case NodeKind::Column:
    case NodeKind::Row:
    case NodeKind::Card:
    case NodeKind::Container:
    case NodeKind::Scroll:
      return std::make_unique<ContainerElement>(parent, kind, root, rootScroll);
    case NodeKind::Text:
      return std::make_unique<LeafElement<LabelControl>>(parent, kind);
    case NodeKind::Button:
      return std::make_unique<LeafElement<ButtonControl>>(parent, kind);
    case NodeKind::TextField:
      return std::make_unique<LeafElement<TextInputControl>>(parent, kind);
    case NodeKind::Checkbox:
      return std::make_unique<LeafElement<CheckboxControl>>(parent, kind);
    case NodeKind::Drawing:
      return std::make_unique<LeafElement<DrawingControl>>(parent, kind);
    case NodeKind::OpenGL:
      return std::make_unique<LeafElement<OpenGLControl>>(parent, kind);
    case NodeKind::IntegerField:
      return std::make_unique<LeafElement<NumberControl>>(parent, kind);
    case NodeKind::Choice:
      return std::make_unique<LeafElement<ChoiceControl>>(parent, kind);
    case NodeKind::Divider:
      return std::make_unique<LeafElement<DividerControl>>(parent, kind);
    case NodeKind::Spacer:
      return std::make_unique<LeafElement<SpacerControl>>(parent, kind);
    case NodeKind::Badge:
      return std::make_unique<LeafElement<BadgeControl>>(parent, kind);
    case NodeKind::Alert:
      return std::make_unique<LeafElement<AlertControl>>(parent, kind);
    case NodeKind::ProgressBar:
      return std::make_unique<LeafElement<ProgressControl>>(parent, kind);
    case NodeKind::Table:
      return std::make_unique<LeafElement<TableControl>>(parent, kind);
    case NodeKind::Tabs:
      return std::make_unique<LeafElement<TabsControl>>(parent, kind);
    case NodeKind::Image:
      return std::make_unique<LeafElement<ImageControl>>(parent, kind);
    case NodeKind::MenuBar:
      return std::make_unique<LeafElement<SpacerControl>>(parent, kind);
  }
  throw std::logic_error("Unknown compose node kind.");
}

const Node* findMenuNode(const Node& node) {
  if (node.kind == NodeKind::MenuBar)
    return &node;
  for (const Node& child : node.children)
    if (const Node* found = findMenuNode(child))
      return found;
  return nullptr;
}

class Reconciler final {
 public:
  Reconciler(wxWindow* frame, const Theme& theme, bool rootScroll = true)
      : frame_(frame), theme_(theme), rootScroll_(rootScroll) {}

  void sync(const Node& rootNode) {
    if (rootNode.hasTheme)
      theme_ = rootNode.theme;
    g_fontFamily = theme_.fontFamily;
    if (!root_) {
      root_ = createElement(frame_, NodeKind::Column, true, rootScroll_);
      auto* frameSizer = new wxBoxSizer(wxVERTICAL);
      frameSizer->Add(root_->outerWindow(), 1, wxEXPAND);
      frame_->SetSizer(frameSizer);
    }
    const wxColour background =
        parseColor(theme_.bodyBackground.hex(), *wxWHITE);
    root_->update(rootNode, theme_, background, true);
    if (auto* viewport =
            dynamic_cast<wxScrolledWindow*>(root_->outerWindow())) {
      viewport->FitInside();
      viewport->Layout();
    }
    applyMenus(rootNode);
    frame_->Layout();
  }

  const Theme& theme() const noexcept { return theme_; }

 private:
 public:
  static void appendMenuItems(wxMenu* menu,
                              const std::vector<MenuItem>& items) {
    for (const MenuItem& item : items) {
      if (item.separator) {
        menu->AppendSeparator();
        continue;
      }
      if (!item.children.empty()) {
        auto* submenu = new wxMenu();
        appendMenuItems(submenu, item.children);
        menu->AppendSubMenu(submenu, toWx(item.label));
        continue;
      }
      wxMenuItem* wxItem =
          item.checked ? menu->AppendCheckItem(wxID_ANY, toWx(item.label))
                       : menu->Append(wxID_ANY, toWx(item.label));
      const int id = wxItem->GetId();
      if (wxItem) {
        if (!item.enabled)
          wxItem->Enable(false);
        if (item.checked)
          wxItem->Check(true);
      }
      if (item.onSelect) {
        auto callback = item.onSelect;
        menu->Bind(
            wxEVT_MENU,
            [callback](wxCommandEvent&) {
              if (callback)
                callback();
            },
            id);
      }
    }
  }

 private:
  void applyMenus(const Node& rootNode) {
    auto* frame = dynamic_cast<wxFrame*>(frame_);
    if (!frame)
      return;
    const Node* menuNode = findMenuNode(rootNode);
    if (!menuNode) {
      if (frame->GetMenuBar())
        frame->SetMenuBar(nullptr);
      return;
    }
    auto* bar = new wxMenuBar();
    for (const MenuSpec& spec : menuNode->menus) {
      auto* menu = new wxMenu();
      appendMenuItems(menu, spec.items);
      bar->Append(menu, toWx(spec.title));
    }
    auto old = frame->GetMenuBar();
    frame->SetMenuBar(bar);
    delete old;
  }

  wxWindow* frame_ = nullptr;
  Theme theme_;
  bool rootScroll_ = true;
  std::unique_ptr<Element> root_;
};

long frameStyle(const WindowOptions& options) {
  long style = wxDEFAULT_FRAME_STYLE;
  if (!options.resizable) {
    style &= ~wxMAXIMIZE_BOX;
    if (!options.sizeIsClient)
      style &= ~wxRESIZE_BORDER;
  }
  return style;
}

class ComposeDropTarget final : public wxFileDropTarget {
 public:
  using Handler = std::function<void(const std::vector<std::string>&)>;
  explicit ComposeDropTarget(Handler handler) : handler_(std::move(handler)) {}
  bool OnDropFiles(wxCoord, wxCoord, const wxArrayString& files) override {
    std::vector<std::string> paths;
    for (const auto& file : files)
      paths.push_back(fromWx(file));
    handler_(paths);
    return true;
  }

 private:
  Handler handler_;
};

// Fixed-size client-area windows keep their resize border and pin min/max
// instead: GTK collapses truly non-resizable windows to their size request.
bool g_pinWindowSize = false;

void applyClientSize(wxWindow* window, int width, int height) {
  window->SetMinSize(wxDefaultSize);
  window->SetMaxSize(wxDefaultSize);
  window->SetClientSize(width, height);
  if (g_pinWindowSize) {
    const wxSize size = window->GetSize();
    window->SetMinSize(size);
    window->SetMaxSize(size);
  }
}

class ComposeFrame final : public wxFrame {
 public:
  ComposeFrame(const WindowOptions& options, Composition::Composable root)
      : wxFrame(nullptr, wxID_ANY, toWx(options.title), wxDefaultPosition,
                wxSize(options.width, options.height), frameStyle(options)),
        options_(options),
        composition_(std::move(root)),
        reconciler_(this, options_.theme, options_.scrollRoot) {
    const wxColour background =
        parseColor(options_.theme.bodyBackground.hex(), *wxWHITE);
    SetBackgroundColour(background);
    if (options_.minWidth > 0 || options_.minHeight > 0)
      SetMinSize(wxSize(std::max(0, options_.minWidth),
                        std::max(0, options_.minHeight)));

    wxWeakRef<ComposeFrame> weak(this);
    composition_.setScheduler([weak] {
      ComposeFrame* frame = weak.get();
      if (!frame)
        return;
      frame->CallAfter([weak] {
        if (ComposeFrame* self = weak.get())
          self->recompose();
      });
    });

    Bind(wxEVT_CLOSE_WINDOW, &ComposeFrame::OnClose, this);
    composition_.render();
    reconciler_.sync(composition_.tree());
    g_pinWindowSize = options_.sizeIsClient && !options_.resizable;
    if (options_.sizeIsClient)
      applyClientSize(this, options_.width, options_.height);
    if (options_.onFilesDropped)
      SetDropTarget(new ComposeDropTarget(options_.onFilesDropped));
    if (options_.center)
      Centre();
  }

  ~ComposeFrame() override { composition_.setScheduler({}); }

 private:
  void OnClose(wxCloseEvent& event) {
    if (options_.onClose) {
      auto callback = options_.onClose;
      try {
        callback();
      } catch (...) {}
    }
    event.Skip();
  }

  void recompose() {
    if (!composition_.dirty())
      return;
    try {
      composition_.render();
      reconciler_.sync(composition_.tree());
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("simpleutils Compose: ") + error.what()));
    }
  }

  WindowOptions options_;
  Composition composition_;
  Reconciler reconciler_;
};

class ComposeDialog final : public wxDialog {
 public:
  ComposeDialog(wxWindow* parent, const DialogOptions& options,
                Composition::Composable root)
      : wxDialog(parent, wxID_ANY, toWx(options.title), wxDefaultPosition,
                 wxSize(options.width, options.height),
                 wxDEFAULT_DIALOG_STYLE |
                     (options.resizable ? wxRESIZE_BORDER : 0) |
                     wxTAB_TRAVERSAL),
        composition_(std::move(root)),
        reconciler_(this, options.theme, options.scrollRoot) {
    const wxColour background =
        parseColor(options.theme.bodyBackground.hex(), *wxWHITE);
    SetBackgroundColour(background);
    if (options.minWidth > 0 || options.minHeight > 0)
      SetMinSize(wxSize(std::max(0, options.minWidth),
                        std::max(0, options.minHeight)));
    wxWeakRef<ComposeDialog> weak(this);
    composition_.setScheduler([weak] {
      ComposeDialog* dialog = weak.get();
      if (!dialog)
        return;
      dialog->CallAfter([weak] {
        if (ComposeDialog* self = weak.get())
          self->recompose();
      });
    });
    Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent&) { EndModal(wxID_CANCEL); });
    composition_.render();
    reconciler_.sync(composition_.tree());
    if (options.center)
      CentreOnParent();
    Layout();
  }

  ~ComposeDialog() override { composition_.setScheduler({}); }

 private:
  void recompose() {
    if (!composition_.dirty() || !IsShown())
      return;
    try {
      composition_.render();
      reconciler_.sync(composition_.tree());
      Layout();
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("simpleutils Compose: ") + error.what()));
    }
  }

  Composition composition_;
  Reconciler reconciler_;
};

std::vector<wxDialog*>& dialogStack() {
  static thread_local std::vector<wxDialog*> stack;
  return stack;
}

wxWindow* modalParent() {
  if (!dialogStack().empty())
    return dialogStack().back();
  return wxTheApp ? wxTheApp->GetTopWindow() : nullptr;
}

class ComposeApp final : public wxApp {
 public:
  WindowOptions options;
  Composition::Composable root;

  bool OnInit() override {
    wxInitAllImageHandlers();
    SetAppName(
        toWx(options.appName.empty() ? "simpleutilsCompose" : options.appName));
    SetAppDisplayName(toWx(options.title));
    try {
      if (options.onStart && !options.onStart())
        return false;
      auto area = wxGetClientDisplayRect();
      options.width = std::min(options.width, area.width - 24);
      options.height = std::min(options.height, area.height - 46);
      auto* frame = new ComposeFrame(options, std::move(root));
      SetTopWindow(frame);
      frame->Show(true);
      return true;
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("simpleutils Compose: ") + error.what()));
      return false;
    }
  }
};

}  // namespace

int run(const WindowOptions& options, Composition::Composable root, int argc,
        char** argv) {
  if (wxTheApp)
    throw std::logic_error("A compose session already exists.");
  auto* app = new ComposeApp();
  app->options = options;
  app->root = std::move(root);
  wxApp::SetInstance(app);
  return wxEntry(argc, argv);
}

void showPopup(const std::vector<MenuItem>& items) {
  if (auto parent = modalParent()) {
    wxMenu popup;
    Reconciler::appendMenuItems(&popup, items);
    parent->PopupMenu(&popup);
  }
}
bool showDialog(const DialogOptions& options, Composition::Composable root) {
  if (!wxTheApp)
    throw std::logic_error(
        "showDialog requires a running compose application.");
  auto bounds = options;
  bounds.height = std::min(bounds.height, wxGetClientDisplayRect().height - 55);
  bounds.width = std::min(bounds.width, wxGetClientDisplayRect().width - 24);
  auto dialog =
      std::make_unique<ComposeDialog>(modalParent(), bounds, std::move(root));
  dialogStack().push_back(dialog.get());
  struct Pop {
    ~Pop() { dialogStack().pop_back(); }
  } pop;
  try {
    return dialog->ShowModal() == wxID_OK;
  } catch (...) {
    throw;
  }
}

void closeDialog(bool accepted) {
  if (!dialogStack().empty()) {
    wxDialog* dialog = dialogStack().back();
    dialog->EndModal(accepted ? wxID_OK : wxID_CANCEL);
  }
}

void closeWindow() {
  if (!wxTheApp)
    return;
  if (wxWindow* top = wxTheApp->GetTopWindow()) {
    if (top->IsShown())
      top->Close();
  }
}

void post(std::function<void()> callback) {
  if (!callback)
    return;
  if (!wxTheApp) {
    callback();
    return;
  }
  wxTheApp->CallAfter([callback = std::move(callback)]() mutable {
    try {
      callback();
    } catch (const std::exception& error) {
      wxLogError("%s",
                 toWx(std::string("simpleutils Compose: ") + error.what()));
    }
  });
}

namespace {
std::string defaultAcceptLabel(const std::string& value) {
  return value.empty() ? "Aceptar" : value;
}
std::string defaultCancelLabel(const std::string& value) {
  return value.empty() ? "Cancelar" : value;
}

DialogOptions dialogOptions(const std::string& title, int width, int height,
                            bool resizable) {
  DialogOptions options;
  options.title = title;
  options.width = width;
  options.height = height;
  options.resizable = resizable;
  return options;
}
}  // namespace

void showMessage(const std::string& title, const std::string& text,
                 MessageKind kind) {
  const bool error = kind == MessageKind::Error;
  const bool warning = kind == MessageKind::Warning;
  const int lines =
      1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
  DialogOptions options =
      dialogOptions(title, 560, std::clamp(210 + lines * 30, 210, 620), true);
  showDialog(options, [text, error, warning](Composer& c) {
    c.Column(Modifier().padding(spacing::lg).gap(spacing::md).weight(1), [&] {
      c.Scroll(Modifier().weight(1), [&] {
        c.Alert(text, error     ? Variant::Danger
                      : warning ? Variant::Warning
                                : Variant::Info);
      });
      c.Row(Modifier().fillMaxWidth(), [&] {
        c.Spacer(Modifier().weight(1));
        c.Button(
            "Aceptar", [] { closeDialog(true); }, Modifier().minWidth(110),
            Variant::Primary);
      });
    });
  });
}

bool showConfirm(const std::string& title, const std::string& text,
                 const std::string& acceptLabel, const std::string& cancelLabel,
                 bool dangerous) {
  bool accepted = false;
  const int lines =
      1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
  DialogOptions options =
      dialogOptions(title, 600, std::clamp(220 + lines * 30, 220, 640), true);
  showDialog(options, [&, text, acceptLabel, cancelLabel,
                       dangerous](Composer& c) {
    c.Column(Modifier().padding(spacing::lg).gap(spacing::md).weight(1), [&] {
      c.Scroll(Modifier().weight(1), [&] {
        c.Alert(text, dangerous ? Variant::Warning : Variant::Info);
      });
      c.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
        c.Spacer(Modifier().weight(1));
        c.OutlineButton(
            defaultCancelLabel(cancelLabel), [&] { closeDialog(false); },
            Modifier().minWidth(110), Variant::Secondary);
        c.Button(
            defaultAcceptLabel(acceptLabel),
            [&] {
              accepted = true;
              closeDialog(true);
            },
            Modifier().minWidth(110),
            dangerous ? Variant::Danger : Variant::Primary);
      });
    });
  });
  return accepted;
}

std::optional<std::string> showPrompt(const std::string& title,
                                      const std::string& text,
                                      const std::string& initial, bool secret,
                                      const std::string& acceptLabel) {
  std::optional<std::string> result;
  const int lines =
      1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
  DialogOptions options =
      dialogOptions(title, 620, std::clamp(250 + lines * 18, 250, 680), false);
  showDialog(options, [&, text, initial, secret, acceptLabel](Composer& c) {
    auto value = c.remember<std::string>("prompt-value", initial);
    auto submit = [&, value] {
      result = value.value();
      closeDialog(true);
    };
    c.Column(Modifier().padding(spacing::lg).gap(spacing::md).weight(1), [&] {
      c.Scroll(Modifier().weight(1), [&] { c.Text(text); });
      c.TextField(
          value.get(), [value](const std::string& next) { value.set(next); },
          {}, Modifier().fillMaxWidth().autoFocus().onSubmit(submit), secret);
      c.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
        c.Spacer(Modifier().weight(1));
        c.OutlineButton(
            "Cancelar", [] { closeDialog(false); }, Modifier().minWidth(110),
            Variant::Secondary);
        c.Button(defaultAcceptLabel(acceptLabel), submit,
                 Modifier().minWidth(110), Variant::Primary);
      });
    });
  });
  return result;
}

std::optional<int> showSelect(const std::string& title, const std::string& text,
                              const std::vector<std::string>& options,
                              int selected, const std::string& acceptLabel) {
  std::optional<int> result;
  const int rows = std::max(1, static_cast<int>(options.size()));
  DialogOptions dialog =
      dialogOptions(title, 640, std::clamp(280 + rows * 44, 280, 760), false);
  showDialog(dialog, [&, text, options, selected, acceptLabel](Composer& c) {
    auto choice = c.remember<int>("select-value", selected >= 0 ? selected : 0);
    c.Column(Modifier().padding(spacing::lg).gap(spacing::sm).weight(1), [&] {
      c.Scroll(Modifier().fillMaxWidth().weight(1).gap(spacing::sm), [&] {
        c.Text(text, Modifier().fillMaxWidth());
        c.Column(Modifier().fillMaxWidth().gap(spacing::xs), [&] {
          for (int i = 0; i < static_cast<int>(options.size()); ++i) {
            const bool active = i == choice.get();
            c.Button(
                options[static_cast<std::size_t>(i)],
                [choice, i] { choice.set(i); },
                Modifier().fillMaxWidth().key("option-" + std::to_string(i)),
                active ? Variant::Primary : Variant::Light);
          }
        });
      });
      c.Row(Modifier().fillMaxWidth(), [&] {
        c.Spacer(Modifier().weight(1));
        c.OutlineButton(
            "Cancelar", [] { closeDialog(false); }, Modifier().minWidth(110),
            Variant::Secondary);
        c.Button(
            defaultAcceptLabel(acceptLabel),
            [&, choice] {
              if (!options.empty())
                result = choice.get();
              closeDialog(true);
            },
            Modifier().minWidth(110), Variant::Primary);
      });
    });
  });
  return result;
}

std::optional<std::string> showFileDialog(const std::string& title,
                                          const std::string& defaultName,
                                          const std::string& wildcard,
                                          bool save, bool confirmOverwrite) {
  long style = save ? wxFD_SAVE : (wxFD_OPEN | wxFD_FILE_MUST_EXIST);
  if (save && confirmOverwrite)
    style |= wxFD_OVERWRITE_PROMPT;
  wxFileDialog dialog(
      modalParent(), toWx(title), wxEmptyString, toWx(defaultName),
      toWx(wildcard.empty() ? "Todos los archivos (*.*)|*.*" : wildcard),
      style);
  if (dialog.ShowModal() != wxID_OK)
    return std::nullopt;
  return fromWx(dialog.GetPath());
}

std::vector<std::string> showOpenFilesDialog(const std::string& title,
                                             const std::string& wildcard) {
  wxFileDialog dialog(modalParent(), toWx(title), wxEmptyString, wxEmptyString,
                      toWx(wildcard.empty() ? "*.*|*.*" : wildcard),
                      wxFD_OPEN | wxFD_FILE_MUST_EXIST | wxFD_MULTIPLE);
  std::vector<std::string> result;
  if (dialog.ShowModal() != wxID_OK)
    return result;
  wxArrayString paths;
  dialog.GetPaths(paths);
  for (const auto& path : paths)
    result.push_back(fromWx(path));
  return result;
}

void setContentSize(int width, int height) {
  if (wxTheApp && wxTheApp->GetTopWindow())
    applyClientSize(wxTheApp->GetTopWindow(), width, height);
}

struct Timer::Impl {
  wxTimer timer;
  std::function<void()> tick;
};
Timer::Timer() : impl_(new Impl()) {
  Impl* impl = impl_;
  impl->timer.Bind(wxEVT_TIMER, [impl](wxTimerEvent&) {
    if (impl->tick)
      impl->tick();
  });
}
Timer::~Timer() {
  impl_->timer.Stop();
  delete impl_;
}
void Timer::start(int milliseconds, std::function<void()> tick) {
  impl_->tick = std::move(tick);
  impl_->timer.Start(milliseconds);
}
void Timer::stop() {
  impl_->timer.Stop();
}

#if UIUTILS_HAS_MEDIA
struct MediaPlayer::Impl {
  wxWeakRef<wxMediaCtrl> control;
  double volume = -1;
  bool wantPlay = false;
  std::function<void()> finished;

  wxMediaCtrl* get() {
    if (!control && wxTheApp && wxTheApp->GetTopWindow()) {
      auto* media = new wxMediaCtrl();
      if (!media->Create(wxTheApp->GetTopWindow(), wxID_ANY, wxEmptyString,
                         wxDefaultPosition, wxSize(0, 0))) {
        delete media;
        return nullptr;
      }
      media->Hide();
      media->Bind(wxEVT_MEDIA_LOADED, [this](wxMediaEvent&) {
        if (volume >= 0)
          control->SetVolume(volume);
        if (wantPlay)
          control->Play();
      });
      media->Bind(wxEVT_MEDIA_FINISHED, [this](wxMediaEvent&) {
        if (finished)
          post(finished);
      });
      control = media;
    }
    return control.get();
  }
};
MediaPlayer::MediaPlayer() : impl_(new Impl()) {}
MediaPlayer::~MediaPlayer() {
  if (impl_->control)
    delete impl_->control.get();
  delete impl_;
}
bool MediaPlayer::play(const std::string& source) {
  auto* media = impl_->get();
  if (!media)
    return false;
  impl_->wantPlay = true;
  const wxString value = toWx(source);
  const bool remote =
      value.StartsWith("http://") || value.StartsWith("https://");
  return remote ? media->Load(wxURI(value)) : media->Load(value);
}
void MediaPlayer::pause() {
  impl_->wantPlay = false;
  if (impl_->control)
    impl_->control->Pause();
}
void MediaPlayer::resume() {
  impl_->wantPlay = true;
  if (impl_->control)
    impl_->control->Play();
}
void MediaPlayer::stop() {
  impl_->wantPlay = false;
  if (impl_->control)
    impl_->control->Stop();
}
void MediaPlayer::setVolume(double volume) {
  impl_->volume = volume;
  if (impl_->control)
    impl_->control->SetVolume(volume);
}
long long MediaPlayer::length() const {
  return impl_->control ? static_cast<long long>(impl_->control->Length()) : 0;
}
void MediaPlayer::seek(long long milliseconds) {
  if (impl_->control)
    impl_->control->Seek(milliseconds);
}
long long MediaPlayer::position() const {
  return impl_->control ? static_cast<long long>(impl_->control->Tell()) : 0;
}
void MediaPlayer::onFinished(std::function<void()> callback) {
  impl_->finished = std::move(callback);
}
#else
struct MediaPlayer::Impl {};
MediaPlayer::MediaPlayer() = default;
MediaPlayer::~MediaPlayer() = default;
bool MediaPlayer::play(const std::string&) {
  return false;
}
void MediaPlayer::pause() {}
void MediaPlayer::resume() {}
void MediaPlayer::stop() {}
void MediaPlayer::setVolume(double) {}
long long MediaPlayer::length() const {
  return 0;
}
void MediaPlayer::seek(long long) {}
long long MediaPlayer::position() const {
  return 0;
}
void MediaPlayer::onFinished(std::function<void()>) {}
#endif

std::optional<std::string> showFolderDialog(const std::string& title) {
  wxDirDialog dialog(modalParent(), toWx(title), wxEmptyString,
                     wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
  if (dialog.ShowModal() != wxID_OK)
    return std::nullopt;
  return fromWx(dialog.GetPath());
}

struct ImageData::Impl {
  wxImage image;
};

ImageData::ImageData() : impl_(new Impl()) {}
ImageData::~ImageData() {
  delete impl_;
}
ImageData::ImageData(const ImageData& other) : impl_(new Impl(*other.impl_)) {}
ImageData& ImageData::operator=(const ImageData& other) {
  if (this != &other)
    impl_->image = other.impl_->image;
  return *this;
}
ImageData::ImageData(ImageData&& other) noexcept : impl_(other.impl_) {
  other.impl_ = nullptr;
}
ImageData& ImageData::operator=(ImageData&& other) noexcept {
  if (this != &other) {
    delete impl_;
    impl_ = other.impl_;
    other.impl_ = nullptr;
  }
  return *this;
}
bool ImageData::load(const std::string& path) {
  if (!impl_)
    impl_ = new Impl();
  wxImage image;
  if (!image.LoadFile(toWx(path), wxBITMAP_TYPE_ANY) || !image.IsOk())
    return false;
  impl_->image = image;
  return true;
}
bool ImageData::loadEncoded(const std::string& bytes) {
  if (!impl_)
    impl_ = new Impl();
  wxMemoryInputStream stream(bytes.data(), bytes.size());
  wxImage image;
  if (!image.LoadFile(stream, wxBITMAP_TYPE_ANY) || !image.IsOk())
    return false;
  impl_->image = image;
  return true;
}
ImageData ImageData::fromPng(const std::string& png) {
  ImageData image;
  (void)image.loadEncoded(png);
  return image;
}
ImageData ImageData::fromPixels(int width, int height, const unsigned char* rgb,
                                const unsigned char* alpha) {
  ImageData result;
  if (!result.impl_)
    result.impl_ = new Impl();
  if (width <= 0 || height <= 0 || !rgb)
    return result;
  wxImage image(width, height, false);
  std::copy(rgb, rgb + static_cast<std::size_t>(width) * height * 3,
            image.GetData());
  if (alpha) {
    image.InitAlpha();
    std::copy(alpha, alpha + static_cast<std::size_t>(width) * height,
              image.GetAlpha());
  }
  result.impl_->image = std::move(image);
  return result;
}
ImageData ImageData::fromSvg(const std::string& svg, int width, int height) {
  ImageData result;
  if (!result.impl_)
    result.impl_ = new Impl();
  const wxSize size(std::max(1, width), std::max(1, height));
  wxBitmapBundle bundle = wxBitmapBundle::FromSVG(svg.c_str(), size);
  if (!bundle.IsOk())
    return result;
  wxBitmap bitmap = bundle.GetBitmap(size);
  if (!bitmap.IsOk())
    return result;
  result.impl_->image = bitmap.ConvertToImage();
  return result;
}
bool ImageData::valid() const {
  return impl_ && impl_->image.IsOk();
}
int ImageData::width() const {
  return valid() ? impl_->image.GetWidth() : 0;
}
int ImageData::height() const {
  return valid() ? impl_->image.GetHeight() : 0;
}
bool ImageData::hasAlpha() const {
  return valid() && impl_->image.HasAlpha();
}
bool ImageData::hasMask() const {
  return valid() && impl_->image.HasMask();
}
unsigned char ImageData::maskRed() const {
  return valid() ? impl_->image.GetMaskRed() : 0;
}
unsigned char ImageData::maskGreen() const {
  return valid() ? impl_->image.GetMaskGreen() : 0;
}
unsigned char ImageData::maskBlue() const {
  return valid() ? impl_->image.GetMaskBlue() : 0;
}
const unsigned char* ImageData::pixels() const {
  return valid() ? impl_->image.GetData() : nullptr;
}
const unsigned char* ImageData::alpha() const {
  return valid() && impl_->image.HasAlpha() ? impl_->image.GetAlpha() : nullptr;
}
void ImageData::resize(int width, int height) {
  if (!valid() || width <= 0 || height <= 0)
    return;
  impl_->image.Rescale(width, height, wxIMAGE_QUALITY_HIGH);
}
ImageData ImageData::scaled(int width, int height) const {
  ImageData result(*this);
  result.resize(width, height);
  return result;
}
std::string ImageData::encodePng() const {
  if (!valid())
    return {};
  wxMemoryOutputStream stream;
  if (!impl_->image.SaveFile(stream, wxBITMAP_TYPE_PNG))
    return {};
  const std::size_t size = stream.GetLength();
  std::string bytes(size, '\0');
  if (size > 0)
    stream.CopyTo(reinterpret_cast<void*>(bytes.data()), size);
  return bytes;
}

struct Preferences::Impl {
  explicit Impl(const std::string& name) : config(toWx(name)) {}
  wxConfig config;
};
Preferences::Preferences(const std::string& applicationName)
    : impl_(new Impl(applicationName)) {}
Preferences::~Preferences() {
  delete impl_;
}
bool Preferences::read(const std::string& key, std::string* value) const {
  wxString text;
  if (!impl_->config.Read(toWx(key), &text))
    return false;
  *value = fromWx(text);
  return true;
}
bool Preferences::read(const std::string& key, long* value) const {
  return impl_->config.Read(toWx(key), value);
}
bool Preferences::read(const std::string& key, bool* value) const {
  return impl_->config.Read(toWx(key), value);
}
bool Preferences::readBool(const std::string& key, bool fallback) const {
  return impl_->config.ReadBool(toWx(key), fallback);
}
bool Preferences::write(const std::string& key, const std::string& value) {
  return impl_->config.Write(toWx(key), toWx(value));
}
bool Preferences::write(const std::string& key, bool value) {
  return impl_->config.Write(toWx(key), value);
}
bool Preferences::write(const std::string& key, long value) {
  return impl_->config.Write(toWx(key), value);
}
void Preferences::setPath(const std::string& path) {
  impl_->config.SetPath(toWx(path));
}
bool Preferences::flush() {
  return impl_->config.Flush();
}

struct ProcessLock::Impl {
  explicit Impl(const std::string& name) : checker(toWx(name)) {}
  wxSingleInstanceChecker checker;
};
ProcessLock::ProcessLock(const std::string& name) : impl_(new Impl(name)) {}
ProcessLock::~ProcessLock() {
  delete impl_;
}
bool ProcessLock::alreadyRunning() const {
  return impl_->checker.IsAnotherRunning();
}

WaitCursor::WaitCursor() {
  wxBeginBusyCursor();
}
WaitCursor::~WaitCursor() {
  wxEndBusyCursor();
}

struct ProgressDialog::Impl {
  Impl(const std::string& title, const std::string& message, int maximum,
       bool abortable)
      : dialog(new wxProgressDialog(
            toWx(title), toWx(message), maximum, modalParent(),
            wxPD_APP_MODAL | wxPD_ELAPSED_TIME | wxPD_AUTO_HIDE |
                (abortable ? wxPD_CAN_ABORT : 0))) {}
  ~Impl() { delete dialog; }
  wxProgressDialog* dialog = nullptr;
  bool cancelled = false;
};
ProgressDialog::ProgressDialog(const std::string& title,
                               const std::string& message, int maximum,
                               bool abortable)
    : impl_(new Impl(title, message, maximum, abortable)) {}
ProgressDialog::~ProgressDialog() {
  delete impl_;
}
bool ProgressDialog::update(int value, const std::string& message) {
  const bool ok = impl_->dialog->Update(value, toWx(message));
  if (!ok)
    impl_->cancelled = true;
  return ok;
}
bool ProgressDialog::pulse(const std::string& message) {
  const bool ok = impl_->dialog->Pulse(toWx(message));
  if (!ok)
    impl_->cancelled = true;
  return ok;
}
bool ProgressDialog::cancelled() const {
  return impl_->cancelled;
}

namespace platform {
std::string dataDirectory(const std::string& appName) {
  auto old = wxTheApp->GetAppName();
  if (!appName.empty())
    wxTheApp->SetAppName(toWx(appName));
  auto path = wxStandardPaths::Get().GetUserLocalDataDir();
  if (!appName.empty())
    wxTheApp->SetAppName(old);
  return fromWx(path);
}
std::string executable() {
  return fromWx(wxStandardPaths::Get().GetExecutablePath());
}
std::string systemUser() {
  return fromWx(wxGetUserId());
}
std::string machineName() {
  return fromWx(wxGetFullHostName());
}
std::string operatingSystem() {
  return fromWx(wxGetOsDescription());
}
long long freeMemory() {
  return wxGetFreeMemory().GetValue();
}
std::string dateTime(const std::string& format, bool utc) {
  auto now = wxDateTime::Now();
  return fromWx((utc ? now.ToUTC() : now).Format(toWx(format)));
}
bool openBrowser(const std::string& url) {
  return wxLaunchDefaultBrowser(toWx(url));
}
bool copyText(const std::string& text) {
  wxClipboardLocker lock;
  if (!lock)
    return false;
  return wxTheClipboard->SetData(new wxTextDataObject(toWx(text)));
}
void debug(const std::string& text) {
  wxLogDebug("%s", toWx(text));
}
void unsetEnvironment(const std::string& name) {
  wxUnsetEnv(toWx(name));
}
std::string decodeUtf8(const std::string& text) {
  return fromWx(wxString::FromUTF8(text.data(), text.size()));
}
std::string lower(const std::string& text) {
  return fromWx(toWx(text).Lower());
}
std::string upper(const std::string& text) {
  return fromWx(toWx(text).Upper());
}
std::string trim(const std::string& text) {
  return fromWx(toWx(text).Trim().Trim(false));
}
std::string fromLatin1(const std::string& text) {
  wxString value;
  value.reserve(text.size());
  for (unsigned char c : text)
    value += wxUniChar(static_cast<unsigned>(c));
  return fromWx(value);
}
std::vector<std::string> fontNames() {
  std::vector<std::string> result;
  for (const wxString& name : wxFontEnumerator::GetFacenames())
    result.push_back(fromWx(name));
  return result;
}
bool fontExists(const std::string& name) {
  return wxFontEnumerator::IsValidFacename(toWx(name));
}
}  // namespace platform

}  // namespace simpleutils::gui::compose
