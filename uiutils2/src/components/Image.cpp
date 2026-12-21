#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void ImageComponent::Image(const std::string& encodedBytes, int width,
                           int height, Modifier modifier) {
  ImageOptions options;
  options.width = width;
  options.height = height;
  Image(ImageSource::bytes(encodedBytes), std::move(options),
        std::move(modifier));
}

void ImageComponent::ImageFile(const std::string& path, int width, int height,
                               Modifier modifier) {
  ImageOptions options;
  options.width = width;
  options.height = height;
  Image(ImageSource::file(path), std::move(options), std::move(modifier));
}

void ImageComponent::Image(ImageSource source, ImageOptions options,
                           Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Image;
  node.binary = std::move(source.value);
  node.imageSourceKind = source.kind;
  node.imageWidth = options.width;
  node.imageHeight = options.height;
  node.imageContentScale = options.contentScale;
  node.text = std::move(options.contentDescription);
  node.placeholder = std::move(options.placeholderText);
  node.imageShowPlaceholder = options.showPlaceholder;
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
