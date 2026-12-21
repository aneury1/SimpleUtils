#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void TextFieldComponent::TextField(
    const std::string& value,
    std::function<void(const std::string&)> onValueChange,
    const std::string& placeholder, Modifier modifier, bool password) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::TextField;
  node.value = value;
  node.placeholder = placeholder;
  node.onValueChange = std::move(onValueChange);
  node.modifier = std::move(modifier);
  node.password = password;
  node.multiline = false;
  node.readOnly = node.modifier.readOnly;
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
