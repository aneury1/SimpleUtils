#include <compose/platform/ImageData.h>
#include "../WxCommon.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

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

}  // namespace simpleutils::gui::compose
