#include <algorithm>
#include <compose/Compose.hpp>
#include <compose/Drawing.hpp>
#include <compose/OpenGL.hpp>
#include <exception>
#include <sstream>

namespace simpleutils::gui::compose {

namespace {
Composition*& activeComposition() {
  static thread_local Composition* active = nullptr;
  return active;
}

template <class T>
void erasePointer(std::vector<T*>& items, T* value) {
  items.erase(std::remove(items.begin(), items.end(), value), items.end());
}

std::string branchSegment(const Node& node, std::size_t index) {
  if (!node.key.empty())
    return node.key;
  return "#" + std::to_string(index);
}
}  // namespace

namespace detail {
Composition* currentComposition() noexcept {
  return activeComposition();
}
void setCurrentComposition(Composition* composition) noexcept {
  activeComposition() = composition;
}
void trackState(StateBase& state) {
  if (Composition* composition = activeComposition())
    composition->track(state);
}
void notifyState(StateBase& state) {
  // Copy the observer list: a callback may detach or destroy an observer.
  const auto observers = state.observers_;
  for (Composition* composition : observers) {
    if (std::find(state.observers_.begin(), state.observers_.end(),
                  composition) != state.observers_.end())
      composition->notifyDirty();
  }
}
}  // namespace detail

StateBase::~StateBase() {
  const auto observers = observers_;
  for (Composition* composition : observers)
    composition->dropState(this);
  observers_.clear();
}

Composition::Composition(Composable root) : composable_(std::move(root)) {}

Composition::~Composition() {
  for (StateBase* state : dependencies_)
    erasePointer(state->observers_, this);
  for (StateBase* state : nextDependencies_)
    erasePointer(state->observers_, this);
  if (activeComposition() == this)
    activeComposition() = nullptr;
}

void Composition::setScheduler(std::function<void()> scheduler) {
  scheduler_ = std::move(scheduler);
  if (!dirty_ && scheduler_)
    scheduled_ = false;
}

void Composition::invalidate() {
  if (rendering_) {
    dirty_ = true;
    return;
  }
  notifyDirty();
}

void Composition::notifyDirty() {
  if (rendering_) {
    dirty_ = true;
    return;
  }
  if (dirty_)
    return;
  dirty_ = true;
  if (scheduler_ && !scheduled_) {
    scheduled_ = true;
    try {
      scheduler_();
    } catch (...) {
      scheduled_ = false;
      throw;
    }
  }
}

void Composition::track(StateBase& state) {
  if (!rendering_)
    return;
  if (std::find(nextDependencies_.begin(), nextDependencies_.end(), &state) ==
      nextDependencies_.end()) {
    nextDependencies_.push_back(&state);
    if (std::find(state.observers_.begin(), state.observers_.end(), this) ==
        state.observers_.end())
      state.observers_.push_back(this);
  }
}

void Composition::dropState(StateBase* state) {
  erasePointer(dependencies_, state);
  erasePointer(nextDependencies_, state);
}

std::shared_ptr<StateBase> Composition::rememberState(
    const std::string& key, std::type_index type,
    const std::function<std::shared_ptr<StateBase>()>& factory) {
  auto found = remembered_.find(key);
  if (found == remembered_.end()) {
    Remembered entry;
    entry.type = type;
    entry.state = factory();
    found = remembered_.emplace(key, std::move(entry)).first;
  } else if (found->second.type != type) {
    throw std::logic_error("Composition: remembered key '" + key +
                           "' changed type.");
  }
  return found->second.state;
}

void Composition::render() {
  if (rendering_) {
    dirty_ = true;
    return;
  }

  struct Guard {
    Composition& self;
    bool committed = false;
    ~Guard() {
      self.rendering_ = false;
      if (!committed) {
        // Drop observers added by an unfinished pass; committed
        // dependencies stay untouched so the previous tree remains live.
        for (StateBase* state : self.nextDependencies_) {
          if (std::find(self.dependencies_.begin(), self.dependencies_.end(),
                        state) == self.dependencies_.end())
            erasePointer(state->observers_, &self);
        }
        self.nextDependencies_.clear();
        self.dirty_ = true;
      }
      if (activeComposition() == &self)
        activeComposition() = nullptr;
    }
  } guard{*this};

  rendering_ = true;
  dirty_ = false;
  scheduled_ = false;

  for (int pass = 0;; ++pass) {
    if (pass >= listRenderLimit) {
      std::ostringstream message;
      message << "Composition: recomposition did not stabilize after "
              << listRenderLimit
              << " passes. A state is probably written during every render.";
      throw std::runtime_error(message.str());
    }

    nextDependencies_.clear();
    usedKeys_.clear();
    dirty_ = false;

    Node next;
    next.kind = NodeKind::Column;
    next.key = "root";

    Composer composer(*this, next);
    activeComposition() = this;
    try {
      if (composable_)
        composable_(composer);
    } catch (...) {
      activeComposition() = nullptr;
      throw;
    }
    activeComposition() = nullptr;

    // A state may have changed while this pass was running. Keep the new
    // dependency set and render again until the tree is stable.
    if (dirty_) {
      for (StateBase* state : dependencies_) {
        if (std::find(nextDependencies_.begin(), nextDependencies_.end(),
                      state) == nextDependencies_.end())
          erasePointer(state->observers_, this);
      }
      dependencies_ = nextDependencies_;
      nextDependencies_.clear();
      continue;
    }

    for (StateBase* state : dependencies_) {
      if (std::find(nextDependencies_.begin(), nextDependencies_.end(),
                    state) == nextDependencies_.end())
        erasePointer(state->observers_, this);
    }
    // New observers were attached during track(); just commit the list.
    dependencies_ = nextDependencies_;
    nextDependencies_.clear();

    for (auto it = remembered_.begin(); it != remembered_.end();) {
      if (usedKeys_.find(it->first) == usedKeys_.end())
        it = remembered_.erase(it);
      else
        ++it;
    }

    tree_ = std::move(next);
    ++renders_;
    dirty_ = false;
    scheduled_ = false;
    guard.committed = true;
    return;
  }
}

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

void Composer::Text(const std::string& text, Modifier modifier) {
  Text(text, TextStyle::Body, std::move(modifier));
}

void Composer::Text(const std::string& text, TextStyle style,
                    Modifier modifier) {
  Node node;
  node.kind = NodeKind::Text;
  node.text = text;
  node.textStyle = style;
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Heading(const std::string& text, int level, Modifier modifier) {
  const int clamped = std::max(1, std::min(6, level));
  static constexpr TextStyle styles[] = {
      TextStyle::Heading1, TextStyle::Heading2, TextStyle::Heading3,
      TextStyle::Heading4, TextStyle::Heading5, TextStyle::Heading6};
  Text(text, styles[static_cast<std::size_t>(clamped - 1)],
       std::move(modifier));
}

void Composer::Column(const Modifier& modifier,
                      const std::function<void()>& body) {
  pushContainer(NodeKind::Column, modifier, body);
}
void Composer::Column(const std::function<void()>& body, Modifier modifier) {
  pushContainer(NodeKind::Column, modifier, body);
}
void Composer::Row(const Modifier& modifier,
                   const std::function<void()>& body) {
  pushContainer(NodeKind::Row, modifier, body);
}
void Composer::Row(const std::function<void()>& body, Modifier modifier) {
  pushContainer(NodeKind::Row, modifier, body);
}
void Composer::Card(const Modifier& modifier,
                    const std::function<void()>& body) {
  pushContainer(NodeKind::Card, modifier, body);
}
void Composer::Card(const std::function<void()>& body, Modifier modifier) {
  pushContainer(NodeKind::Card, modifier, body);
}
void Composer::Container(const Modifier& modifier,
                         const std::function<void()>& body) {
  pushContainer(NodeKind::Container, modifier, body);
}
void Composer::Container(const std::function<void()>& body, Modifier modifier) {
  pushContainer(NodeKind::Container, modifier, body);
}
void Composer::Scroll(const Modifier& modifier,
                      const std::function<void()>& body) {
  pushContainer(NodeKind::Scroll, modifier, body);
}
void Composer::Scroll(const std::function<void()>& body, Modifier modifier) {
  pushContainer(NodeKind::Scroll, modifier, body);
}

void Composer::Spacer(Modifier modifier) {
  Node node;
  node.kind = NodeKind::Spacer;
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Divider(Modifier modifier) {
  Node node;
  node.kind = NodeKind::Divider;
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Button(const std::string& label, std::function<void()> onClick,
                      Modifier modifier, Variant variant, ButtonSize size) {
  Node node;
  node.kind = NodeKind::Button;
  node.text = label;
  node.onClick = std::move(onClick);
  node.modifier = std::move(modifier);
  node.variant = variant;
  node.buttonSize = size;
  node.outline = false;
  addNode(std::move(node));
}

void Composer::OutlineButton(const std::string& label,
                             std::function<void()> onClick, Modifier modifier,
                             Variant variant, ButtonSize size) {
  Node node;
  node.kind = NodeKind::Button;
  node.text = label;
  node.onClick = std::move(onClick);
  node.modifier = std::move(modifier);
  node.variant = variant;
  node.buttonSize = size;
  node.outline = true;
  addNode(std::move(node));
}

void Composer::TextField(const std::string& value,
                         std::function<void(const std::string&)> onValueChange,
                         const std::string& placeholder, Modifier modifier,
                         bool password) {
  Node node;
  node.kind = NodeKind::TextField;
  node.value = value;
  node.placeholder = placeholder;
  node.onValueChange = std::move(onValueChange);
  node.modifier = std::move(modifier);
  node.password = password;
  node.multiline = false;
  node.readOnly = node.modifier.readOnly;
  addNode(std::move(node));
}

void Composer::TextArea(const std::string& value,
                        std::function<void(const std::string&)> onValueChange,
                        const std::string& placeholder, Modifier modifier) {
  Node node;
  node.kind = NodeKind::TextField;
  node.value = value;
  node.placeholder = placeholder;
  node.onValueChange = std::move(onValueChange);
  node.modifier = std::move(modifier);
  node.password = false;
  node.multiline = true;
  node.readOnly = node.modifier.readOnly;
  addNode(std::move(node));
}

void Composer::Checkbox(const std::string& label, bool checked,
                        std::function<void(bool)> onCheckedChange,
                        Modifier modifier) {
  Node node;
  node.kind = NodeKind::Checkbox;
  node.text = label;
  node.checked = checked;
  node.onCheckedChange = std::move(onCheckedChange);
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Choice(const std::vector<std::string>& options, int selected,
                      std::function<void(int)> onSelectionChange,
                      Modifier modifier) {
  Node node;
  node.kind = NodeKind::Choice;
  node.options = options;
  node.selected = selected;
  node.onSelectionChange = std::move(onSelectionChange);
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Badge(const std::string& text, Variant variant,
                     Modifier modifier) {
  Node node;
  node.kind = NodeKind::Badge;
  node.text = text;
  node.variant = variant;
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Alert(const std::string& text, Variant variant,
                     Modifier modifier) {
  Node node;
  node.kind = NodeKind::Alert;
  node.text = text;
  node.variant = variant;
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::ProgressBar(int value, int maximum, Variant variant,
                           Modifier modifier) {
  Node node;
  node.kind = NodeKind::ProgressBar;
  node.progress = value;
  node.progressMax = maximum;
  node.variant = variant;
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Table(
    const std::vector<std::string>& headers,
    const std::vector<std::vector<std::string>>& rows, Modifier modifier,
    int selectedRow, std::function<void(int)> onRowSelected, bool multiSelect,
    const std::vector<int>& selectedRows,
    std::function<void(const std::vector<int>&)> onSelectionChanged,
    std::function<void(int)> onRowActivated) {
  Node node;
  node.kind = NodeKind::Table;
  node.headers = headers;
  node.rows = rows;
  node.selectedRow = selectedRow;
  node.multiSelect = multiSelect;
  node.selectedRows = selectedRows;
  node.onRowSelected = std::move(onRowSelected);
  node.onSelectionChanged = std::move(onSelectionChanged);
  node.onRowActivated = std::move(onRowActivated);
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Tabs(const std::vector<std::string>& labels, int selected,
                    std::function<void(int)> onSelectionChange,
                    Modifier modifier) {
  Node node;
  node.kind = NodeKind::Tabs;
  node.options = labels;
  node.selected = selected;
  node.onSelectionChange = std::move(onSelectionChange);
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Image(const std::string& encodedBytes, int width, int height,
                     Modifier modifier) {
  Node node;
  node.kind = NodeKind::Image;
  node.binary = encodedBytes;
  node.imageWidth = width;
  node.imageHeight = height;
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::Canvas(const DrawingSpec& spec, Modifier modifier) {
  if (!spec.viewport || !spec.draw)
    throw std::invalid_argument("Canvas requires viewport and draw callback");
  Node node;
  node.kind = NodeKind::Drawing;
  node.drawing = std::make_shared<DrawingSpec>(spec);
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}
void Composer::OpenGLPanel(const OpenGLSpec& spec, Modifier modifier) {
  if (spec.targetFPS < 1 || spec.targetFPS > 240)
    throw std::invalid_argument("OpenGLPanel targetFPS must be 1..240");
  if (spec.majorVersion < 3 ||
      (spec.majorVersion == 3 && spec.minorVersion < 3) ||
      spec.minorVersion < 0)
    throw std::invalid_argument("OpenGLPanel requires OpenGL 3.3 or later");
  Node node;
  node.kind = NodeKind::OpenGL;
  node.openGL = std::make_shared<OpenGLSpec>(spec);
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}

void Composer::IntegerField(int value, int minimum, int maximum,
                            std::function<void(int)> changed, Modifier modifier,
                            int step) {
  if (minimum > maximum || step < 1)
    throw std::invalid_argument("Invalid integer field bounds");
  Node node;
  node.kind = NodeKind::IntegerField;
  node.minimum = minimum;
  node.maximum = maximum;
  node.step = step;
  node.selected = std::clamp(value, minimum, maximum);
  node.onSelectionChange = std::move(changed);
  node.modifier = std::move(modifier);
  addNode(std::move(node));
}
void Composer::MenuBar(const std::vector<MenuSpec>& menus) {
  Node node;
  node.kind = NodeKind::MenuBar;
  node.menus = menus;
  addNode(std::move(node));
}

void Composer::SetTheme(const Theme& theme) {
  if (stack_.empty())
    return;
  Node* root = stack_.front();
  root->hasTheme = true;
  root->theme = theme;
}

}  // namespace simpleutils::gui::compose
