#pragma once
#include <compose/Export.hpp>
#include <string>

namespace simpleutils::gui::compose {

/// Toolkit-free RGB image container used for logos and image import/export.
class ST_COMPOSE_API ImageData {
 public:
  ImageData();
  ~ImageData();
  ImageData(const ImageData&);
  ImageData& operator=(const ImageData&);
  ImageData(ImageData&&) noexcept;
  ImageData& operator=(ImageData&&) noexcept;

  bool load(const std::string& path);
  bool loadEncoded(const std::string& bytes);
  static ImageData fromPng(const std::string& png);
  static ImageData fromPixels(int width, int height, const unsigned char* rgb,
                              const unsigned char* alpha = nullptr);
  static ImageData fromSvg(const std::string& svg, int width, int height);
  bool valid() const;
  int width() const;
  int height() const;
  bool hasAlpha() const;
  bool hasMask() const;
  unsigned char maskRed() const;
  unsigned char maskGreen() const;
  unsigned char maskBlue() const;
  const unsigned char* pixels() const;
  const unsigned char* alpha() const;
  void resize(int width, int height);
  ImageData scaled(int width, int height) const;
  std::string encodePng() const;

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

}  // namespace simpleutils::gui::compose
