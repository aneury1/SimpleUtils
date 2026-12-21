#include <cassert>
#include <cmath>
#include <compose/Compose.hpp>
#include <iostream>
#include "../src/components/ImageLayout.h"

using namespace simpleutils::gui::compose;

bool near(double a, double b) {
  return std::abs(a - b) < 0.001;
}

int main() {
  // All five scaling strategies, invalid dimensions, and aspect-ratio sizing.
  using namespace simpleutils::gui::compose::detail;
  auto fit = imagePlacement(ContentScale::Fit, 200, 100, 100, 100);
  assert(near(fit.x, 0) && near(fit.y, 25) && near(fit.width, 100) &&
         near(fit.height, 50));
  auto crop = imagePlacement(ContentScale::Crop, 200, 100, 100, 100);
  assert(near(crop.x, -50) && near(crop.y, 0) && near(crop.width, 200) &&
         near(crop.height, 100));
  auto stretch = imagePlacement(ContentScale::FillBounds, 200, 100, 100, 100);
  assert(near(stretch.width, 100) && near(stretch.height, 100));
  auto inside = imagePlacement(ContentScale::Inside, 20, 10, 100, 100);
  assert(near(inside.width, 20) && near(inside.height, 10) &&
         near(inside.x, 40));
  auto none = imagePlacement(ContentScale::None, 200, 100, 100, 60);
  assert(near(none.x, -50) && near(none.y, -20));
  assert(imagePlacement(ContentScale::Crop, 0, 100, 100, 100).width == 0);
  auto byWidth = preferredImageSize(120, 0, 200, 100);
  assert(byWidth.width == 120 && byWidth.height == 60);
  auto byHeight = preferredImageSize(0, 60, 200, 100);
  assert(byHeight.width == 120 && byHeight.height == 60);
  auto natural = preferredImageSize(0, 0, 1024, 512);
  assert(natural.width == 512 && natural.height == 256);
  auto missing = preferredImageSize(0, 0, 0, 0);
  assert(missing.width == 96 && missing.height == 72);

  // Embedded zero bytes are retained; local file paths remain lazy.
  const std::string bytes("a\0b", 3);
  State<Theme> active(themes::Arctic());
  Composition composition([&](Composer& c) {
    c.SetTheme(active.get());
    c.Image(bytes, 64, 32, Modifier().key("legacy"));
    c.ImageFile("assets/logo.png", 90, 60, Modifier().key("file"));
    ImageOptions options;
    options.contentScale = ContentScale::Crop;
    options.contentDescription = "Logo";
    options.placeholderText = "Unavailable";
    options.showPlaceholder = false;
    c.Image(ImageSource::bytes(bytes), options,
            Modifier().key("custom").size(120, 80).radius(9).border("#123456"));
  });
  composition.render();
  const auto* old = composition.tree().find("legacy");
  assert(old && old->binary == bytes && old->imageWidth == 64 &&
         old->imageHeight == 32);
  const auto* file = composition.tree().find("file");
  assert(file && file->imageSourceKind == ImageSourceKind::File);
  assert(file->binary == "assets/logo.png" && file->imageWidth == 90);
  const auto* image = composition.tree().find("custom");
  assert(image && image->kind == NodeKind::Image &&
         image->imageContentScale == ContentScale::Crop);
  assert(image->text == "Logo" && image->placeholder == "Unavailable" &&
         !image->imageShowPlaceholder);
  assert(image->modifier.radiusPx == 9 &&
         image->modifier.borderColor == "#123456");
  Theme changed = active.get();
  changed.imageRadius += 1;
  changed.imageBackground = "#223344";
  assert(changed != active.get());
  active.set(changed);
  assert(composition.dirty());
  composition.render();
  assert(composition.tree().theme.imageBackground == Color("#223344"));
  assert(composition.tree().find("custom")->binary == bytes);
  std::cout << "Image API, geometry, binary source, file source, and theme "
               "recomposition passed\n";
}
