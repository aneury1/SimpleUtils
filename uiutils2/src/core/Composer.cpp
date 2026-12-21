#include <compose/Composer.h>

namespace simpleutils::gui::compose {

namespace {
std::string branchSegment(const Node& node, std::size_t index) {
  if (!node.key.empty())
    return node.key;
  return "#" + std::to_string(index);
}
}  // namespace

Composer::Composer(Composition& owner, Node& root) : owner_(owner) {
  stack_.push_back(&root);
  paths_.emplace_back();
}

void Composer::addNode(Node node) {
  if (node.key.empty())
    node.key = node.modifier.keyValue;
  stack_.back()->children.push_back(std::move(node));
}

void Composer::pushContainer(NodeKind kind, const Modifier& modifier,
                             const std::function<void()>& body) {
  Node node;
  node.kind = kind;
  node.modifier = modifier;
  node.key = modifier.keyValue;

  const std::size_t index = stack_.back()->children.size();
  addNode(std::move(node));
  Node* placed = &stack_.back()->children.back();

  const std::string& parentPath = paths_.back();
  const std::string segment = branchSegment(*placed, index);
  std::string branchPath =
      parentPath.empty() ? segment : parentPath + "/" + segment;

  stack_.push_back(placed);
  paths_.push_back(std::move(branchPath));
  try {
    if (body)
      body();
    stack_.pop_back();
    paths_.pop_back();
  } catch (...) {
    stack_.pop_back();
    paths_.pop_back();
    throw;
  }
}

void Composer::SetTheme(const Theme& theme) {
  if (stack_.empty())
    return;
  Node* root = stack_.front();
  root->hasTheme = true;
  root->theme = theme;
}

}  // namespace simpleutils::gui::compose
