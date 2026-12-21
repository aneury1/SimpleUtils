#pragma once
#include <compose/Modifier.h>

namespace simpleutils::gui::compose {

class Composer;

/// Layout of an image within its allocated content rectangle.
enum class ContentScale {
  Fit,         // Preserve aspect ratio; entire image is visible.
  Crop,        // Preserve aspect ratio; fill bounds, clipping excess.
  FillBounds,  // Stretch to fill the rectangle.
  Inside,      // Fit without enlarging a small image.
  None         // Original pixel dimensions, centered and clipped.
};

enum class ImageSourceKind { EncodedBytes, File };

/// The bytes must be a complete encoded image (e.g. PNG), not Base64 text.
/// File paths refer to local files. Network loading is not performed.
struct ImageSource {
  ImageSourceKind kind = ImageSourceKind::EncodedBytes;
  std::string value;

  static ImageSource bytes(std::string encoded) {
    return {ImageSourceKind::EncodedBytes, std::move(encoded)};
  }
  static ImageSource file(std::string path) {
    return {ImageSourceKind::File, std::move(path)};
  }
};

struct ImageOptions {
  int width = 0;
  int height = 0;
  ContentScale contentScale = ContentScale::Fit;
  std::string contentDescription;
  std::string placeholderText = "Image unavailable";
  bool showPlaceholder = true;
};

/// Toolkit-independent Image API.
class ST_COMPOSE_API ImageComponent {
  friend class Composer;
  ImageComponent() = default;

 protected:
  ~ImageComponent() = default;

 public:
  // Original overload remains source compatible.
  void Image(const std::string& encodedBytes, int width = 0, int height = 0,
             Modifier modifier = {});
  // Flexible image source and presentation.
  void Image(ImageSource source, ImageOptions options = {},
             Modifier modifier = {});
  void ImageFile(const std::string& path, int width = 0, int height = 0,
                 Modifier modifier = {});
};

}  // namespace simpleutils::gui::compose
