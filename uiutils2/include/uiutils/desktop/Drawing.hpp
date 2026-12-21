#pragma once
#include <functional>
#include <memory>
#include <string>
#include <uiutils/desktop/Options.hpp>
#include <vector>
namespace simpleutils::gui::desktop {
class Widget;
struct Bridge;
using String = std::string;
struct Point {
  int x, y;
  Point(int x = -1, int y = -1) : x(x), y(y) {}
};
struct Size {
  int x, y;
  Size(int w = -1, int h = -1) : x(w), y(h) {}
  int width() const { return x; }
  int height() const { return y; }
};
struct Rect {
  int x, y, width, height;
  Rect(int x = 0, int y = 0, int w = 0, int h = 0)
      : x(x), y(y), width(w), height(h) {}
  Rect(Point p, Size s) : Rect(p.x, p.y, s.x, s.y) {}
  bool contains(Point p) const {
    return p.x >= x && p.x < x + width && p.y >= y && p.y < y + height;
  }
  bool operator!=(Rect b) const {
    return x != b.x || y != b.y || width != b.width || height != b.height;
  }
};
/// Resource representations stay private to the rendering backend.
class Resource {
  friend struct Bridge;
  std::shared_ptr<void> data_;
};
struct UIUTILS_API Color {
  String value;
  Color(String hex = "#000000") : value(std::move(hex)) {}
  Color(const char* hex) : value(hex) {}
  Color(int r, int g, int b);
  const String& hex() const { return value; }
  double luminance() const;
};
struct Brush {
  Color color;
  bool transparent = false;
  Brush(Color c, bool t = false) : color(std::move(c)), transparent(t) {}
};
struct Pen {
  Color color;
  double width = 1;
  bool transparent = false;
  Pen(Color c, double w = 1, bool t = false)
      : color(std::move(c)), width(w), transparent(t) {}
};
inline const Color black{"#000000"};
inline const Pen noStroke{black, 1, true}, blackStroke{black};
inline const Brush noFill{black, true}, blackFill{black},
    whiteFill{Color("#FFFFFF")};
enum class Family { Default, Sans, Mono };
class UIUTILS_API Font : public Resource {
 public:
  Font();
  Font(int points);
  Font(Size pixels);
  Font& family(Family);
  Font& bold(bool = true);
  void setFaceName(const String&);
  void setNumericWeight(int);
  void setFractionalPointSize(double);
  void setPointSize(int);
  bool operator!=(const Font&) const;
};
class UIUTILS_API Image : public Resource {
 public:
  Image();
  Image(int width, int height);
  Image(const void* png, size_t bytes);
  bool load(const String& path);
  bool loadPng(const void* data, size_t n);
  std::vector<unsigned char> png() const;
  bool valid() const;
  int width() const;
  int height() const;
  unsigned char* pixels() const;
  unsigned char* alpha() const;
  bool hasAlpha() const;
  bool hasMask() const;
  unsigned char maskRed() const;
  unsigned char maskGreen() const;
  unsigned char maskBlue() const;
  void resize(int, int);
  Image scaled(int, int) const;
};
class UIUTILS_API Bitmap : public Resource {
 public:
  Bitmap();
  Bitmap(const Image&);
  Bitmap(int w, int h, int depth = 24);
  static Bitmap svg(const String&, Size);
  int width() const;
  int height() const;
  bool valid() const;
  Image image() const;
};
/// A short-lived drawing surface for paint events, bitmap output or the current printed page.
class UIUTILS_API Surface : public Resource {
  friend struct Bridge;

 public:
  Surface();
  explicit Surface(Widget*);
  Surface(const Surface&) = delete;
  Surface& operator=(const Surface&) = delete;
  void select(const Bitmap&);
  void releaseBitmap();
  void clear();
  void background(Brush);
  void stroke(Pen);
  void fill(Brush);
  void setFont(const Font&);
  void textColor(Color);
  void scale(double, double);
  void clip(Rect);
  void resetClip();
  void measure(const String&, int*, int*, int*);
  void text(const String&, int, int);
  void line(int, int, int, int);
  void rect(int, int, int, int);
  void rounded(int, int, int, int, double);
  void bitmap(const Bitmap&, int, int, bool = false);
};
class UIUTILS_API Path : public Resource {
 public:
  void moveTo(double, double);
  void lineTo(double, double);
  void quadTo(double, double, double, double);
  void curveTo(double, double, double, double, double, double);
  void closePath();
};
class UIUTILS_API Canvas : public Resource {
 public:
  static std::unique_ptr<Canvas> create(Surface&);
  void push();
  void pop();
  void translate(double, double);
  void rotate(double);
  void scale(double, double);
  void clip(double, double, double, double);
  Path path();
  void strokePath(const Path&);
  void fillPath(const Path&);
  void stroke(Pen);
  void fill(Brush);
  void setFont(const Font&, Color);
  void measure(const String&, double*, double*);
  void text(const String&, double, double);
  void line(double, double, double, double);
  void rect(double, double, double, double);
  void rounded(double, double, double, double, double);
  void ellipse(double, double, double, double);
  void bitmap(const Bitmap&, double, double, double, double);
};
struct PageMetrics {
  Rect printable, paper;
  int dpiX, dpiY;
};
struct PrintOptions {
  bool prompt = true;
  int copies = 1;
  String printer;
  Size paperMillimeters;
};
class UIUTILS_API PrintJob {
 public:
  explicit PrintJob(String t) : title(std::move(t)) {}
  virtual ~PrintJob() = default;
  virtual int pagesCount() const = 0;
  virtual bool render(int page, Surface&, const PageMetrics&) = 0;
  bool print(Widget*, const PrintOptions& opts = {});
  String title;
};
}  // namespace simpleutils::gui::desktop
