#include <wx/bmpbndl.h>
#include <wx/mstream.h>
#include <wx/print.h>
#include <cmath>
#include "DesktopPrivate.hpp"

namespace simpleutils::gui::desktop {
Color::Color(int r, int g, int b)
    : value(utf8(wxColour(r, g, b).GetAsString(wxC2S_HTML_SYNTAX))) {}
double Color::luminance() const {
  return ink(*this).GetLuminance();
}
Font::Font() {
  Bridge::store(*this,
                new wxFont(wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT)));
}
Font::Font(int n) {
  Bridge::store(*this, new wxFont(wxFontInfo(n)));
}
Font::Font(Size s) {
  Bridge::store(*this, new wxFont(wxFontInfo(extent(s))));
}
Font& Font::family(Family f) {
  resource<wxFont>(*this).SetFamily(f == Family::Mono   ? wxFONTFAMILY_TELETYPE
                                    : f == Family::Sans ? wxFONTFAMILY_SWISS
                                                        : wxFONTFAMILY_DEFAULT);
  return *this;
}
Font& Font::bold(bool b) {
  resource<wxFont>(*this).SetWeight(b ? wxFONTWEIGHT_BOLD
                                      : wxFONTWEIGHT_NORMAL);
  return *this;
}
void Font::setFaceName(const String& name) {
  resource<wxFont>(*this).SetFaceName(toNative(name));
}
void Font::setNumericWeight(int n) {
  resource<wxFont>(*this).SetNumericWeight(n);
}
void Font::setFractionalPointSize(double n) {
  resource<wxFont>(*this).SetFractionalPointSize(n);
}
void Font::setPointSize(int n) {
  resource<wxFont>(*this).SetPointSize(n);
}
bool Font::operator!=(const Font& other) const {
  return nativeFont(*this) != nativeFont(other);
}
Image::Image() {
  Bridge::store(*this, new wxImage);
}
Image::Image(int w, int h) {
  Bridge::store(*this, new wxImage(w, h));
}
Image::Image(const void* bytes, size_t size) : Image() {
  loadPng(bytes, size);
}
bool Image::load(const String& path) {
  return resource<wxImage>(*this).LoadFile(toNative(path), wxBITMAP_TYPE_ANY);
}
bool Image::loadPng(const void* data, size_t n) {
  wxMemoryInputStream input(data, n);
  return resource<wxImage>(*this).LoadFile(input, wxBITMAP_TYPE_PNG);
}
std::vector<unsigned char> Image::png() const {
  wxMemoryOutputStream out;
  if (!resource<wxImage>(*this).SaveFile(out, wxBITMAP_TYPE_PNG))
    throw std::runtime_error("No se pudo convertir a PNG.");
  std::vector<unsigned char> bytes(out.GetSize());
  out.CopyTo(bytes.data(), bytes.size());
  return bytes;
}
void Image::resize(int w, int h) {
  resource<wxImage>(*this).Rescale(w, h, wxIMAGE_QUALITY_HIGH);
}
Image Image::scaled(int w, int h) const {
  Image out;
  Bridge::store(out, new wxImage(resource<wxImage>(*this).Scale(
                         w, h, wxIMAGE_QUALITY_HIGH)));
  return out;
}
Bitmap::Bitmap() {
  Bridge::store(*this, new wxBitmap);
}
Bitmap::Bitmap(const Image& src) {
  Bridge::store(*this, new wxBitmap(resource<wxImage>(src)));
}
Bitmap::Bitmap(int w, int h, int depth) {
  Bridge::store(*this, new wxBitmap(w, h, depth));
}
Bitmap Bitmap::svg(const String& xml, Size size) {
  auto svg = wxBitmapBundle::FromSVG(xml.c_str(), extent(size));
  Bitmap out;
  if (svg.IsOk())
    Bridge::store(out, new wxBitmap(svg.GetBitmap(extent(size))));
  return out;
}
int Bitmap::width() const {
  return nativeBitmap(*this).GetWidth();
}
int Bitmap::height() const {
  return nativeBitmap(*this).GetHeight();
}
bool Bitmap::valid() const {
  return nativeBitmap(*this).IsOk();
}
Image Bitmap::image() const {
  Image out;
  Bridge::store(out, new wxImage(nativeBitmap(*this).ConvertToImage()));
  return out;
}
wxDC& Bridge::dc(const Surface& surface) {
  return resource<wxDC>(surface);
}
Surface::Surface() {
  Bridge::store<wxDC>(*this, new wxMemoryDC);
}
Surface::Surface(Widget* target) {
  Bridge::store<wxDC>(*this, new wxAutoBufferedPaintDC(win(target)));
}
void Surface::select(const Bitmap& bitmap) {
  dynamic_cast<wxMemoryDC&>(Bridge::dc(*this))
      .SelectObject(resource<wxBitmap>(bitmap));
}
void Surface::releaseBitmap() {
  dynamic_cast<wxMemoryDC&>(Bridge::dc(*this)).SelectObject(wxNullBitmap);
}
static wxBrush brush(Brush fill) {
  return fill.transparent ? *wxTRANSPARENT_BRUSH : wxBrush(ink(fill.color));
}
void Surface::background(Brush fill) {
  Bridge::dc(*this).SetBackground(brush(fill));
}
void Surface::stroke(Pen s) {
  Bridge::dc(*this).SetPen(
      s.transparent ? *wxTRANSPARENT_PEN
                    : wxPen(ink(s.color), int(std::lround(s.width))));
}
void Surface::fill(Brush f) {
  Bridge::dc(*this).SetBrush(brush(f));
}
void Surface::setFont(const Font& f) {
  Bridge::dc(*this).SetFont(nativeFont(f));
}
void Surface::textColor(Color c) {
  Bridge::dc(*this).SetTextForeground(ink(c));
}
void Surface::clip(Rect r) {
  Bridge::dc(*this).SetClippingRegion(area(r));
}
void Surface::measure(const String& t, int* w, int* h, int* descent) {
  Bridge::dc(*this).GetTextExtent(toNative(t), w, h, descent);
}
void Surface::text(const String& t, int x, int y) {
  Bridge::dc(*this).DrawText(toNative(t), x, y);
}
void Surface::bitmap(const Bitmap& b, int x, int y, bool mask) {
  Bridge::dc(*this).DrawBitmap(nativeBitmap(b), x, y, mask);
}
std::unique_ptr<Canvas> Canvas::create(Surface& target) {
  auto* dc = dynamic_cast<wxAutoBufferedPaintDC*>(&Bridge::dc(target));
  if (!dc)
    return {};
  auto* context = wxGraphicsContext::Create(*dc);
  if (!context)
    return {};
  auto canvas = std::make_unique<Canvas>();
  Bridge::store(*canvas, context);
  return canvas;
}
Path Canvas::path() {
  Path p;
  Bridge::store(
      p, new wxGraphicsPath(resource<wxGraphicsContext>(*this).CreatePath()));
  return p;
}
void Canvas::strokePath(const Path& p) {
  resource<wxGraphicsContext>(*this).StrokePath(resource<wxGraphicsPath>(p));
}
void Canvas::fillPath(const Path& p) {
  resource<wxGraphicsContext>(*this).FillPath(resource<wxGraphicsPath>(p));
}
void Canvas::stroke(Pen s) {
  auto& ctx = resource<wxGraphicsContext>(*this);
  if (s.transparent)
    ctx.SetPen(*wxTRANSPARENT_PEN);
  else
    ctx.SetPen(ctx.CreatePen(wxGraphicsPenInfo(ink(s.color)).Width(s.width)));
}
void Canvas::fill(Brush f) {
  resource<wxGraphicsContext>(*this).SetBrush(brush(f));
}
void Canvas::setFont(const Font& f, Color c) {
  resource<wxGraphicsContext>(*this).SetFont(nativeFont(f), ink(c));
}
void Canvas::measure(const String& text, double* w, double* h) {
  resource<wxGraphicsContext>(*this).GetTextExtent(toNative(text), w, h);
}
void Canvas::text(const String& t, double x, double y) {
  resource<wxGraphicsContext>(*this).DrawText(toNative(t), x, y);
}
void Canvas::bitmap(const Bitmap& b, double x, double y, double w, double h) {
  resource<wxGraphicsContext>(*this).DrawBitmap(nativeBitmap(b), x, y, w, h);
}
bool Image::valid() const {
  return resource<wxImage>(*this).IsOk();
}
int Image::width() const {
  return resource<wxImage>(*this).GetWidth();
}
int Image::height() const {
  return resource<wxImage>(*this).GetHeight();
}
unsigned char* Image::pixels() const {
  return resource<wxImage>(*this).GetData();
}
unsigned char* Image::alpha() const {
  return resource<wxImage>(*this).GetAlpha();
}
bool Image::hasAlpha() const {
  return resource<wxImage>(*this).HasAlpha();
}
bool Image::hasMask() const {
  return resource<wxImage>(*this).HasMask();
}
unsigned char Image::maskRed() const {
  return resource<wxImage>(*this).GetMaskRed();
}
unsigned char Image::maskGreen() const {
  return resource<wxImage>(*this).GetMaskGreen();
}
unsigned char Image::maskBlue() const {
  return resource<wxImage>(*this).GetMaskBlue();
}
void Path::moveTo(double p0, double p1) {
  resource<wxGraphicsPath>(*this).MoveToPoint(p0, p1);
}
void Path::lineTo(double p0, double p1) {
  resource<wxGraphicsPath>(*this).AddLineToPoint(p0, p1);
}
void Path::quadTo(double p0, double p1, double p2, double p3) {
  resource<wxGraphicsPath>(*this).AddQuadCurveToPoint(p0, p1, p2, p3);
}
void Path::curveTo(double p0, double p1, double p2, double p3, double p4,
                   double p5) {
  resource<wxGraphicsPath>(*this).AddCurveToPoint(p0, p1, p2, p3, p4, p5);
}
void Path::closePath() {
  resource<wxGraphicsPath>(*this).CloseSubpath();
}
void Canvas::push() {
  resource<wxGraphicsContext>(*this).PushState();
}
void Canvas::pop() {
  resource<wxGraphicsContext>(*this).PopState();
}
void Canvas::translate(double p0, double p1) {
  resource<wxGraphicsContext>(*this).Translate(p0, p1);
}
void Canvas::rotate(double p0) {
  resource<wxGraphicsContext>(*this).Rotate(p0);
}
void Canvas::scale(double p0, double p1) {
  resource<wxGraphicsContext>(*this).Scale(p0, p1);
}
void Canvas::clip(double p0, double p1, double p2, double p3) {
  resource<wxGraphicsContext>(*this).Clip(p0, p1, p2, p3);
}
void Canvas::line(double p0, double p1, double p2, double p3) {
  resource<wxGraphicsContext>(*this).StrokeLine(p0, p1, p2, p3);
}
void Canvas::rect(double p0, double p1, double p2, double p3) {
  resource<wxGraphicsContext>(*this).DrawRectangle(p0, p1, p2, p3);
}
void Canvas::rounded(double p0, double p1, double p2, double p3, double p4) {
  resource<wxGraphicsContext>(*this).DrawRoundedRectangle(p0, p1, p2, p3, p4);
}
void Canvas::ellipse(double p0, double p1, double p2, double p3) {
  resource<wxGraphicsContext>(*this).DrawEllipse(p0, p1, p2, p3);
}
void Surface::clear() {
  Bridge::dc(*this).Clear();
}
void Surface::scale(double p0, double p1) {
  Bridge::dc(*this).SetUserScale(p0, p1);
}
void Surface::resetClip() {
  Bridge::dc(*this).DestroyClippingRegion();
}
void Surface::line(int p0, int p1, int p2, int p3) {
  Bridge::dc(*this).DrawLine(p0, p1, p2, p3);
}
void Surface::rect(int p0, int p1, int p2, int p3) {
  Bridge::dc(*this).DrawRectangle(p0, p1, p2, p3);
}
void Surface::rounded(int p0, int p1, int p2, int p3, double p4) {
  Bridge::dc(*this).DrawRoundedRectangle(p0, p1, p2, p3, p4);
}
namespace {
class NativeJob final : public wxPrintout {
  PrintJob& job;

 public:
  explicit NativeJob(PrintJob& j) : wxPrintout(toNative(j.title)), job(j) {}
  bool HasPage(int n) override { return n > 0 && n <= job.pagesCount(); }
  void GetPageInfo(int* lo, int* hi, int* from, int* to) override {
    *lo = *from = 1;
    *hi = *to = job.pagesCount();
  }
  bool OnPrintPage(int n) override {
    if (!GetDC() || !HasPage(n))
      return false;
    MapScreenSizeToPaper();
    PageMetrics info{dimensions(GetLogicalPageRect()),
                     dimensions(GetLogicalPaperRect()), 0, 0};
    GetPPIScreen(&info.dpiX, &info.dpiY);
    Surface surface;
    Bridge::borrow(surface, GetDC());
    return job.render(n, surface, info);
  }
};
}  // namespace
bool PrintJob::print(Widget* parent, const PrintOptions& opts) {
  NativeJob printout(*this);
  wxPrintDialogData settings;
  settings.SetAllPages(true);
  settings.SetNoCopies(opts.copies);
  auto& driver = settings.GetPrintData();
  if (!opts.printer.empty())
    driver.SetPrinterName(toNative(opts.printer));
  driver.SetNoCopies(opts.copies);
  if (opts.paperMillimeters.x > 0 && opts.paperMillimeters.y > 0) {
    driver.SetPaperId(wxPAPER_NONE);
    driver.SetPaperSize(extent(opts.paperMillimeters));
  }
  wxPrinter printer(&settings);
  if (printer.Print(win(parent), &printout, opts.prompt))
    return true;
  if (wxPrinter::GetLastError() == wxPRINTER_ERROR)
    throw std::runtime_error("La impresora no está disponible.");
  return false;
}
}  // namespace simpleutils::gui::desktop
