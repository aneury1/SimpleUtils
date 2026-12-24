#include <compose/Printing.hpp>

#include <wx/bitmap.h>
#include <wx/brush.h>
#include <wx/dc.h>
#include <wx/dcmemory.h>
#include <wx/font.h>
#include <wx/pen.h>
#include <wx/print.h>
#include <wx/wx.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>

namespace simpleutils::gui::compose {
namespace {

wxString toWxLocal(const std::string& value) {
  return wxString::FromUTF8(value.data(), value.size());
}

wxColour colorFromHex(const std::string& hex, const wxColour& fallback) {
  if (hex.empty())
    return fallback;
  std::string digits = hex.front() == '#' ? hex.substr(1) : hex;
  if (digits.size() == 3)
    digits = {digits[0], digits[0], digits[1], digits[1], digits[2], digits[2]};
  if (digits.size() != 6)
    return fallback;
  auto value = [](char c) -> int {
    if (c >= '0' && c <= '9')
      return c - '0';
    if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
      return c - 'A' + 10;
    return -1;
  };
  int channels[6];
  for (int i = 0; i < 6; ++i) {
    channels[i] = value(digits[static_cast<std::size_t>(i)]);
    if (channels[i] < 0)
      return fallback;
  }
  return wxColour(static_cast<unsigned char>(channels[0] * 16 + channels[1]),
                  static_cast<unsigned char>(channels[2] * 16 + channels[3]),
                  static_cast<unsigned char>(channels[4] * 16 + channels[5]));
}

wxImage imageFromData(const ImageData& data) {
  const int width = data.width();
  const int height = data.height();
  wxImage image(std::max(1, width), std::max(1, height), false);
  if (!data.valid() || width <= 0 || height <= 0)
    return image;
  const std::size_t pixels =
      static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  std::copy(data.pixels(), data.pixels() + pixels * 3, image.GetData());
  if (data.hasAlpha() && data.alpha()) {
    image.InitAlpha();
    std::copy(data.alpha(), data.alpha() + pixels, image.GetAlpha());
  }
  return image;
}

PixelRect pixelFromRect(const wxRect& rect) {
  return PixelRect{rect.x, rect.y, rect.width, rect.height};
}

}  // namespace

struct BitmapCanvas::Impl {
  int width = 0;
  int height = 0;
  std::unique_ptr<wxMemoryDC> memory;
  wxBitmap bitmap;
  wxDC* dc = nullptr;
  wxFont font;
  wxColour textColor = *wxBLACK;
  bool printing = false;

  Impl() : font(wxFontInfo(12).Family(wxFONTFAMILY_SWISS)) {}
};

BitmapCanvas::BitmapCanvas(int width, int height) : impl_(new Impl()) {
  if (width <= 0 || height <= 0)
    throw std::invalid_argument("BitmapCanvas requires a positive size.");
  impl_->width = width;
  impl_->height = height;
  impl_->bitmap.Create(width, height, 24);
  if (!impl_->bitmap.IsOk())
    throw std::runtime_error("No se pudo crear la superficie de dibujo.");
  impl_->memory = std::make_unique<wxMemoryDC>();
  impl_->memory->SelectObject(impl_->bitmap);
  impl_->dc = impl_->memory.get();
}

BitmapCanvas::BitmapCanvas(Impl* impl) : impl_(impl) {}

BitmapCanvas::~BitmapCanvas() {
  if (impl_ && impl_->memory)
    impl_->memory->SelectObject(wxNullBitmap);
  delete impl_;
}

int BitmapCanvas::width() const {
  return impl_ ? impl_->width : 0;
}
int BitmapCanvas::height() const {
  return impl_ ? impl_->height : 0;
}

void BitmapCanvas::clear(const std::string& color) {
  if (!impl_ || !impl_->dc)
    return;
  impl_->dc->SetBackground(wxBrush(colorFromHex(color, *wxWHITE)));
  impl_->dc->Clear();
}

void BitmapCanvas::fillRect(int x, int y, int width, int height,
                            const std::string& color) {
  if (!impl_ || !impl_->dc || width <= 0 || height <= 0)
    return;
  impl_->dc->SetPen(*wxTRANSPARENT_PEN);
  impl_->dc->SetBrush(wxBrush(colorFromHex(color, *wxBLACK)));
  impl_->dc->DrawRectangle(x, y, width, height);
}

void BitmapCanvas::drawLine(int x1, int y1, int x2, int y2,
                            const std::string& color, int width) {
  if (!impl_ || !impl_->dc)
    return;
  impl_->dc->SetPen(wxPen(colorFromHex(color, *wxBLACK), std::max(1, width)));
  impl_->dc->DrawLine(x1, y1, x2, y2);
}

void BitmapCanvas::setFont(int pixelHeight, bool bold,
                           const std::string& family) {
  if (!impl_)
    return;
  wxFontInfo info(wxSize(0, std::max(1, pixelHeight)));
  info.Family(wxFONTFAMILY_SWISS);
  if (bold)
    info.Bold();
  impl_->font = wxFont(info);
  if (!family.empty())
    impl_->font.SetFaceName(toWxLocal(family));
}

void BitmapCanvas::setTextColor(const std::string& color) {
  if (impl_)
    impl_->textColor = colorFromHex(color, *wxBLACK);
}

void BitmapCanvas::drawText(const std::string& text, int x, int y) {
  if (!impl_ || !impl_->dc)
    return;
  impl_->dc->SetFont(impl_->font);
  impl_->dc->SetTextForeground(impl_->textColor);
  impl_->dc->DrawText(toWxLocal(text), x, y);
}

void BitmapCanvas::drawImage(const ImageData& image, int x, int y, int width,
                             int height) {
  if (!impl_ || !impl_->dc || !image.valid() || width <= 0 || height <= 0)
    return;
  wxImage pixels = imageFromData(image);
  if (pixels.GetWidth() != width || pixels.GetHeight() != height)
    pixels = pixels.Scale(width, height, wxIMAGE_QUALITY_HIGH);
  if (!pixels.HasAlpha())
    pixels.InitAlpha();
  wxBitmap bitmap(pixels);
  if (bitmap.IsOk())
    impl_->dc->DrawBitmap(bitmap, x, y, true);
}

std::pair<int, int> BitmapCanvas::measureText(const std::string& text,
                                              int* descent) const {
  if (!impl_ || !impl_->dc)
    return {0, 0};
  impl_->dc->SetFont(impl_->font);
  int width = 0;
  int height = 0;
  impl_->dc->GetTextExtent(toWxLocal(text), &width, &height, descent);
  return {width, height};
}

ImageData BitmapCanvas::image() const {
  if (!impl_ || impl_->printing || !impl_->bitmap.IsOk())
    return {};
  wxImage pixels = impl_->bitmap.ConvertToImage();
  if (!pixels.IsOk())
    return {};
  ImageData result = ImageData::fromPixels(
      pixels.GetWidth(), pixels.GetHeight(), pixels.GetData(),
      pixels.HasAlpha() ? pixels.GetAlpha() : nullptr);
  return result;
}

struct PrintingCanvasAccess {
  static BitmapCanvas create(wxDC* dc, int width, int height) {
    auto impl = std::make_unique<BitmapCanvas::Impl>();
    impl->printing = true;
    impl->dc = dc;
    impl->width = std::max(1, width);
    impl->height = std::max(1, height);
    return BitmapCanvas(impl.release());
  }
};

PrintJob::PrintJob(std::string value) : title(std::move(value)) {}
PrintJob::~PrintJob() = default;

namespace {
class NativePrintout final : public wxPrintout {
 public:
  explicit NativePrintout(PrintJob& job)
      : wxPrintout(toWxLocal(job.title)), job_(job) {}
  bool HasPage(int page) override {
    return page > 0 && page <= job_.pagesCount();
  }
  void GetPageInfo(int* minimum, int* maximum, int* from, int* to) override {
    *minimum = *from = 1;
    *maximum = *to = job_.pagesCount();
  }
  bool OnPrintPage(int page) override {
    if (!GetDC() || !HasPage(page))
      return false;
    MapScreenSizeToPaper();
    const wxRect paper = GetLogicalPaperRect();
    const wxRect printable = GetLogicalPageRect();
    PageMetrics metrics;
    metrics.paper = pixelFromRect(paper);
    metrics.printable = pixelFromRect(printable);
    metrics.dpiX = 0;
    metrics.dpiY = 0;
    GetPPIScreen(&metrics.dpiX, &metrics.dpiY);

    BitmapCanvas canvas = PrintingCanvasAccess::create(GetDC(), printable.width,
                                                       printable.height);
    wxDCClipper clip(*GetDC(), printable);
    return job_.render(page, canvas, metrics);
  }

 private:
  PrintJob& job_;
};
}  // namespace

bool PrintJob::print(const PrintOptions& options) {
  NativePrintout printout(*this);
  wxPrintDialogData settings;
  settings.SetAllPages(true);
  settings.SetNoCopies(std::max(1, options.copies));
  auto& driver = settings.GetPrintData();
  if (!options.printer.empty())
    driver.SetPrinterName(toWxLocal(options.printer));
  driver.SetNoCopies(std::max(1, options.copies));
  if (options.paperWidthMillimeters > 0 && options.paperHeightMillimeters > 0) {
    driver.SetPaperId(wxPAPER_NONE);
    driver.SetPaperSize(
        wxSize(options.paperWidthMillimeters, options.paperHeightMillimeters));
  }
  wxPrinter printer(&settings);
  wxWindow* parent = wxTheApp ? wxTheApp->GetTopWindow() : nullptr;
  if (printer.Print(parent, &printout, options.prompt))
    return true;
  if (wxPrinter::GetLastError() == wxPRINTER_ERROR)
    throw std::runtime_error("La impresora no está disponible.");
  return false;
}

}  // namespace simpleutils::gui::compose
