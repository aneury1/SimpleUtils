#pragma once
#include <wx/spinctrl.h>
#include <compose/Compose.hpp>

#include <wx/bmpbndl.h>
#include <wx/busyinfo.h>
#include <wx/clipbrd.h>
#include <wx/config.h>
#include <wx/dcbuffer.h>
#include <wx/dirdlg.h>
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

namespace simpleutils::gui::compose::wxbackend {

wxString toWx(const std::string& value);
std::string fromWx(const wxString& value);
wxColour parseColor(const std::string& hex, const wxColour& fallback);
wxColour mixColor(const wxColour& a, const wxColour& b, double amount);
extern std::string g_fontFamily;
wxFont makeFont(int points, bool bold, bool monospace = false);
struct VariantColors {
  wxColour base;
  wxColour hover;
  wxColour active;
  wxColour contrast;
  wxColour subtleBackground;
  wxColour subtleBorder;
  wxColour subtleText;
  wxColour border;
  wxColour outlineText;
};
VariantColors variantColors(const Theme& theme, Variant variant);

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

int fontForStyle(const Theme& theme, TextStyle style);
bool styleIsBold(TextStyle style);
wxColour colorForStyle(const Theme& theme, TextStyle style);
wxFont styleFont(const Theme& theme, TextStyle style);
void fillRect(wxGraphicsContext& gc, double w, double h, const wxColour& color);
void fillRounded(wxGraphicsContext& gc, double x, double y, double w, double h,
                 double radius, const wxColour& fill, bool drawBorder,
                 const wxColour& border, double borderWidth);
void drawCenteredText(wxGraphicsContext& gc, const wxString& text,
                      const wxFont& font, const wxColour& color, double x,
                      double y, double w, double h);
void addWindowConstraint(wxWindow* window, const Modifier& modifier);
void drawBlock(wxGraphicsContext& gc, const TextBlock& block,
               const wxFont& font, const wxColour& color, double x, double y);

}  // namespace simpleutils::gui::compose::wxbackend
