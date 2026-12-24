#pragma once
#include <array>
#include <compose/Platform.hpp>
namespace simpleutils::gui::compose {
struct Point {
  int x = 0, y = 0;
};
struct Rect {
  int x = 0, y = 0, width = 0, height = 0;
  bool contains(Point p) const {
    return p.x >= x && p.x < x + width && p.y >= y && p.y < y + height;
  }
};
struct VectorPath {
  std::vector<std::array<double, 7>> segments;
  void moveTo(double x, double y) { segments.push_back({0, x, y}); }
  void lineTo(double x, double y) { segments.push_back({1, x, y}); }
  void quadTo(double x, double y, double a, double b) {
    segments.push_back({2, x, y, a, b});
  }
  void curveTo(double x, double y, double a, double b, double u, double v) {
    segments.push_back({3, x, y, a, b, u, v});
  }
  void closePath() { segments.push_back({4}); }
};
struct DrawScope {
  virtual ~DrawScope() = default;
  virtual void push() = 0;
  virtual void pop() = 0;
  virtual void translate(double, double) = 0;
  virtual void scale(double, double) = 0;
  virtual void rotate(double) = 0;
  virtual void clip(double, double, double, double) = 0;
  virtual void stroke(const std::string&, double width = 1) = 0;
  virtual void fill(const std::string&) = 0;
  /// Pen with a dashed (or dotted) pattern.
  virtual void dashedStroke(const std::string&, double width, bool dotted) = 0;
  /// Set the brush to a two-stop gradient.
  virtual void linearGradient(double x1, double y1, double x2, double y2,
                              const std::string& from,
                              const std::string& to) = 0;
  virtual void radialGradient(double fx, double fy, double cx, double cy,
                              double radius, const std::string& from,
                              const std::string& to) = 0;
  /// Font sized in points, optionally monospaced.
  virtual void setPointFont(int points, bool bold, bool monospace,
                            const std::string& color) = 0;
  virtual void rounded(double, double, double, double, double) = 0;
  virtual void ellipse(double, double, double, double) = 0;
  virtual void line(double, double, double, double) = 0;
  virtual void setFont(int pixels, int weight, const std::string& face,
                       const std::string& color) = 0;
  virtual void measure(const std::string&, double*, double*) = 0;
  virtual void text(const std::string&, double, double) = 0;
  virtual void bitmap(const ImageData&, double, double, double, double) = 0;
  VectorPath path() { return {}; }
  virtual void fillPath(const VectorPath&) = 0;
  virtual void strokePath(const VectorPath&) = 0;
};
namespace key {
inline constexpr int Escape = 27, Tab = 9, Enter = 13, Space = 32, Up = 256,
                     Down = 257;
}
struct KeyEvent {
  int key;
  bool ctrl, shift, alt;
  bool handled = true;
  void skip() { handled = false; }
};
/// A native, single-line editor placed over a drawing in content pixels.
struct CanvasEditor {
  Rect bounds;
  std::string value, background, foreground, label;
  int fontPixels = 16;
  bool requestFocus = false, focused = false, selectAll = true;
};
struct Viewport {
  Point size, offset, extent, scrollTo{-1, -1};
  double density = 1;
  std::string tooltip;
  CanvasEditor editor;
};
struct DrawingSpec {
  std::shared_ptr<Viewport> viewport = std::make_shared<Viewport>();
  std::function<void(DrawScope&)> draw;
  std::function<void(Point)> onMove, onPress;
  /// Left-button drag (mouse captured), release and double click.
  std::function<void(Point)> onDrag, onRelease, onDoubleClick;
  std::function<void(KeyEvent&)> onKey;
  std::function<void()> onContext;
  std::function<void(const std::string&)> onEdit;
  std::function<void()> onSubmit;
};
}  // namespace simpleutils::gui::compose
