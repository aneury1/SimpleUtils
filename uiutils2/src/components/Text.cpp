#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void TextComponent::Text(const std::string& text, Modifier modifier) {
  Text(text, TextStyle::Body, std::move(modifier));
}

void TextComponent::Text(const std::string& text, TextStyle style,
                         Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Text;
  node.text = text;
  node.textStyle = style;
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
