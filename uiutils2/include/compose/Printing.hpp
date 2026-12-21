#pragma once
#include <compose/Export.hpp>
#include <compose/Platform.hpp>
#include <memory>
#include <string>

namespace simpleutils::gui::compose {

struct PrintingCanvasAccess;

/// Pixel rectangle using a top-left origin.
struct PixelRect {
  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;
};

struct PageMetrics {
  PixelRect printable;
  PixelRect paper;
  int dpiX = 0;
  int dpiY = 0;
};

struct PrintOptions {
  bool prompt = true;
  int copies = 1;
  std::string printer;
  int paperWidthMillimeters = 0;
  int paperHeightMillimeters = 0;
};

/// Toolkit-free raster or printer drawing surface used by tickets, ESC/POS
/// raster generation and custom painted previews.
class ST_COMPOSE_API BitmapCanvas {
 public:
  explicit BitmapCanvas(int width, int height);
  ~BitmapCanvas();
  BitmapCanvas(const BitmapCanvas&) = delete;
  BitmapCanvas& operator=(const BitmapCanvas&) = delete;

  int width() const;
  int height() const;
  void clear(const std::string& color = "#ffffff");
  void fillRect(int x, int y, int width, int height,
                const std::string& color = "#000000");
  void drawLine(int x1, int y1, int x2, int y2,
                const std::string& color = "#000000", int width = 1);
  void setFont(int pixelHeight, bool bold = false,
               const std::string& family = {});
  void setTextColor(const std::string& color);
  void drawText(const std::string& text, int x, int y);
  void drawImage(const ImageData& image, int x, int y, int width, int height);
  std::pair<int, int> measureText(const std::string& text,
                                  int* descent = nullptr) const;
  ImageData image() const;

 private:
  friend class PrintJob;
  friend struct PrintingCanvasAccess;
  struct Impl;
  explicit BitmapCanvas(Impl* printingImpl);
  Impl* impl_ = nullptr;
};

class ST_COMPOSE_API PrintJob {
 public:
  explicit PrintJob(std::string title);
  virtual ~PrintJob();
  PrintJob(const PrintJob&) = delete;
  PrintJob& operator=(const PrintJob&) = delete;
  virtual int pagesCount() const = 0;
  virtual bool render(int pageNumber, BitmapCanvas& canvas,
                      const PageMetrics& metrics) = 0;
  bool print(const PrintOptions& options = {});
  std::string title;
};

}  // namespace simpleutils::gui::compose
