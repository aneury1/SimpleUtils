#pragma once
#include <compose/components/Image.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace simpleutils::gui::compose::detail {

struct ImageSize {
  int width, height;
};
struct ImageRect {
  double x, y, width, height;
};

inline int imageDimension(double value) {
  return static_cast<int>(std::round(std::clamp(
      value, 1.0, static_cast<double>(std::numeric_limits<int>::max()))));
}

inline ImageSize preferredImageSize(int width, int height, int sourceWidth,
                                    int sourceHeight) {
  if (sourceWidth <= 0 || sourceHeight <= 0)
    return {width > 0 ? width : 96, height > 0 ? height : 72};
  if (width <= 0 && height <= 0)
    width = std::min(sourceWidth, 512);
  if (width <= 0)
    width = imageDimension(static_cast<double>(height) * sourceWidth /
                           sourceHeight);
  if (height <= 0)
    height =
        imageDimension(static_cast<double>(width) * sourceHeight / sourceWidth);
  return {width, height};
}

/// Rectangle relative to the available content area; crop/none can
/// deliberately extend beyond bounds and must be clipped by the renderer.
inline ImageRect imagePlacement(ContentScale scale, int sourceWidth,
                                int sourceHeight, double width, double height) {
  if (sourceWidth <= 0 || sourceHeight <= 0 || width <= 0 || height <= 0)
    return {0, 0, 0, 0};
  if (scale == ContentScale::FillBounds)
    return {0, 0, width, height};
  const double sx = width / sourceWidth, sy = height / sourceHeight;
  double factor = std::min(sx, sy);
  switch (scale) {
    case ContentScale::Crop:
      factor = std::max(sx, sy);
      break;
    case ContentScale::Inside:
      factor = std::min(1.0, factor);
      break;
    case ContentScale::None:
      factor = 1.0;
      break;
    default:
      break;
  }
  const double w = sourceWidth * factor, h = sourceHeight * factor;
  return {(width - w) / 2, (height - h) / 2, w, h};
}

}  // namespace simpleutils::gui::compose::detail
