#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void TextAreaComponent::TextArea(
    const std::string& value,
    std::function<void(const std::string&)> onValueChange,
    const std::string& placeholder, Modifier modifier) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::TextField;
  node.value = value;
  node.placeholder = placeholder;
  node.onValueChange = std::move(onValueChange);
  node.modifier = std::move(modifier);
  node.password = false;
  node.multiline = true;
  node.readOnly = node.modifier.readOnly;
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
