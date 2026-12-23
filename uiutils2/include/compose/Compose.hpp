#pragma once
#include <algorithm>
#include <compose/Export.hpp>
#include <compose/Theme.hpp>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <utility>
#include <vector>

namespace simpleutils::gui::compose {

struct EdgeInsets {
  int top = 0;
  int right = 0;
  int bottom = 0;
  int left = 0;
};

/// Fluent Compose-style modifier for layout, spacing and Bootstrap visual overrides.
/// Keys are optional; when present they let the reconciler preserve a control
/// when siblings are inserted, removed or reordered.
struct Modifier {
  EdgeInsets paddingValue{};
  bool hasPadding = false;
  int gapPx = 0;
  int widthPx = 0;
  int heightPx = 0;
  int minWidthPx = 0;
  int minHeightPx = 0;
  int weightValue = 0;
  bool fillWidth = false;
  bool fillHeight = false;
  bool isEnabled = true;
  std::string backgroundColor;
  std::string foregroundColor;
  std::string borderColor;
  int borderWidthPx = -1;
  int radiusPx = -1;
  std::string keyValue;
  bool readOnly = false;
  std::string stripeColor;
  bool alignLeft = false;
  int characterLimit = 0;
  bool focusInitially = false;
  std::function<void()> submit;
  Modifier& maxLength(int n) {
    characterLimit = n;
    return *this;
  }
  Modifier& autoFocus(bool value = true) {
    focusInitially = value;
    return *this;
  }
  Modifier& onSubmit(std::function<void()> action) {
    submit = std::move(action);
    return *this;
  }

  Modifier& padding(int all) {
    paddingValue.top = paddingValue.right = paddingValue.bottom =
        paddingValue.left = all;
    hasPadding = true;
    return *this;
  }
  Modifier& padding(int vertical, int horizontal) {
    paddingValue.top = paddingValue.bottom = vertical;
    paddingValue.left = paddingValue.right = horizontal;
    hasPadding = true;
    return *this;
  }
  Modifier& padding(int top, int right, int bottom, int left) {
    paddingValue.top = top;
    paddingValue.right = right;
    paddingValue.bottom = bottom;
    paddingValue.left = left;
    hasPadding = true;
    return *this;
  }
  /// Spacing between children of Column/Row containers.
  Modifier& gap(int pixels) {
    gapPx = pixels;
    return *this;
  }
  Modifier& width(int pixels) {
    widthPx = pixels;
    return *this;
  }
  Modifier& height(int pixels) {
    heightPx = pixels;
    return *this;
  }
  Modifier& size(int width, int height) {
    widthPx = width;
    heightPx = height;
    return *this;
  }
  Modifier& minWidth(int pixels) {
    minWidthPx = pixels;
    return *this;
  }
  Modifier& minHeight(int pixels) {
    minHeightPx = pixels;
    return *this;
  }
  Modifier& weight(int factor) {
    weightValue = factor;
    return *this;
  }
  Modifier& fillMaxWidth(bool value = true) {
    fillWidth = value;
    return *this;
  }
  Modifier& fillMaxHeight(bool value = true) {
    fillHeight = value;
    return *this;
  }
  Modifier& background(const Color& color) {
    backgroundColor = color.hex();
    return *this;
  }
  Modifier& background(const char* hex) {
    backgroundColor = hex ? hex : "";
    return *this;
  }
  Modifier& textColor(const Color& color) {
    foregroundColor = color.hex();
    return *this;
  }
  Modifier& textColor(const char* hex) {
    foregroundColor = hex ? hex : "";
    return *this;
  }
  Modifier& border(const Color& color, int width = 1) {
    borderColor = color.hex();
    borderWidthPx = width;
    return *this;
  }
  Modifier& border(const char* hex, int width = 1) {
    borderColor = hex ? hex : "";
    borderWidthPx = width;
    return *this;
  }
  Modifier& radius(int pixels) {
    radiusPx = pixels;
    return *this;
  }
  Modifier& enabled(bool value = true) {
    isEnabled = value;
    return *this;
  }
  Modifier& disabled() {
    isEnabled = false;
    return *this;
  }
  Modifier& key(const std::string& value) {
    keyValue = value;
    return *this;
  }
  Modifier& key(const char* value) {
    keyValue = value ? value : "";
    return *this;
  }
  Modifier& readonly(bool value = true) {
    readOnly = value;
    return *this;
  }
  Modifier& striped(const Color& color) {
    stripeColor = color.hex();
    return *this;
  }
  Modifier& striped(const char* hex) {
    stripeColor = hex ? hex : "";
    return *this;
  }
  Modifier& textAlignLeft(bool value = true) {
    alignLeft = value;
    return *this;
  }
  Modifier& fill() {
    fillWidth = true;
    fillHeight = true;
    return *this;
  }
};

enum class NodeKind {
  Column,
  Row,
  Card,
  Container,
  Text,
  Button,
  TextField,
  Checkbox,
  Choice,
  Divider,
  Spacer,
  Badge,
  Alert,
  ProgressBar,
  Table,
  Scroll,
  Tabs,
  Image,
  MenuBar,
  IntegerField,
  Drawing,
  OpenGL
};

enum class TextStyle {
  Body,
  Lead,
  Muted,
  Small,
  Heading1,
  Heading2,
  Heading3,
  Heading4,
  Heading5,
  Heading6,
  Code
};

/// A native menu entry rendered in the window menu bar or a submenu.
struct MenuItem {
  std::string label;
  std::function<void()> onSelect;
  bool enabled = true;
  bool separator = false;
  bool checked = false;
  int commandId = 0;
  std::vector<MenuItem> children;
};

struct MenuSpec {
  std::string title;
  std::vector<MenuItem> items;
};

/// Immutable description node produced by a Composition. The native backend
/// reconciles this tree against native controls by key/position and kind.
struct DrawingSpec;
struct OpenGLSpec;
struct Node {
  std::shared_ptr<DrawingSpec> drawing;
  std::shared_ptr<OpenGLSpec> openGL;
  int minimum = 0, maximum = 0, step = 1;
  NodeKind kind = NodeKind::Column;
  std::string key;
  std::string text;
  std::string value;
  std::string placeholder;
  bool checked = false;
  bool password = false;
  bool multiline = false;
  bool readOnly = false;
  bool outline = false;
  Variant variant = Variant::Primary;
  ButtonSize buttonSize = ButtonSize::Medium;
  TextStyle textStyle = TextStyle::Body;
  Modifier modifier;
  std::vector<Node> children;
  std::vector<std::string> options;
  int selected = -1;
  int progress = 0;
  int progressMax = 100;
  std::vector<std::string> headers;
  std::vector<std::vector<std::string>> rows;
  int selectedRow = -1;
  bool multiSelect = false;
  std::vector<int> selectedRows;
  std::string binary;
  int imageWidth = 0;
  int imageHeight = 0;
  std::vector<MenuSpec> menus;
  bool hasTheme = false;
  Theme theme;
  std::function<void()> onClick;
  std::function<void(const std::string&)> onValueChange;
  std::function<void(bool)> onCheckedChange;
  std::function<void(int)> onSelectionChange;
  std::function<void(int)> onRowSelected;
  std::function<void(const std::vector<int>&)> onSelectionChanged;
  std::function<void(int)> onRowActivated;

  const Node* find(const std::string& wanted) const noexcept {
    if (!wanted.empty() && key == wanted)
      return this;
    for (const auto& child : children)
      if (const Node* found = child.find(wanted))
        return found;
    return nullptr;
  }
};

class Composition;
class Composer;

class StateBase;

namespace detail {
ST_COMPOSE_API Composition* currentComposition() noexcept;
ST_COMPOSE_API void setCurrentComposition(Composition* composition) noexcept;
ST_COMPOSE_API void trackState(StateBase& state);
ST_COMPOSE_API void notifyState(StateBase& state);
}  // namespace detail

/// Base of observable cells. Observers are the compositions currently reading
/// the cell while rendering. Destroying a cell detaches it from those compositions.
class ST_COMPOSE_API StateBase {
  friend class Composition;
  friend void detail::notifyState(StateBase& state);
  std::vector<Composition*> observers_;

 public:
  StateBase() = default;
  StateBase(const StateBase&) = delete;
  StateBase& operator=(const StateBase&) = delete;
  virtual ~StateBase();
};

template <class T>
class StateCell final : public StateBase {
 public:
  explicit StateCell(T initial = {}) : value_(std::move(initial)) {}
  T value_;
};

/// Copyable handle to an observable value. Reads inside a render register a
/// dependency; writes invalidate every composition subscribed to the cell.
template <class T>
class State {
 public:
  State() = default;
  explicit State(T initial)
      : cell_(std::make_shared<StateCell<T>>(std::move(initial))) {}
  explicit State(std::shared_ptr<StateCell<T>> cell) : cell_(std::move(cell)) {}

  bool valid() const noexcept { return static_cast<bool>(cell_); }
  const T& get() const {
    if (cell_)
      detail::trackState(*cell_);
    static const T empty{};
    return cell_ ? cell_->value_ : empty;
  }
  const T& value() const noexcept {
    static const T empty{};
    return cell_ ? cell_->value_ : empty;
  }
  void set(T next) const {
    if (!cell_ || cell_->value_ == next)
      return;
    cell_->value_ = std::move(next);
    detail::notifyState(*cell_);
  }
  template <class F>
  void update(F&& transform) const {
    if (cell_)
      set(transform(cell_->value_));
  }

 private:
  std::shared_ptr<StateCell<T>> cell_;
};

class ST_COMPOSE_API Composition {
 public:
  using Composable = std::function<void(Composer&)>;

  explicit Composition(Composable root = {});
  ~Composition();
  Composition(const Composition&) = delete;
  Composition& operator=(const Composition&) = delete;

  /// Optional callback used to post a recomposition (for example through the native event loop).
  void setScheduler(std::function<void()> scheduler);
  /// Mark the description tree stale.
  void invalidate();
  /// Rebuild the tree, retrying if a tracked state changes during the pass.
  void render();

  bool dirty() const noexcept { return dirty_; }
  const Node& tree() const noexcept { return tree_; }
  std::size_t renderCount() const noexcept { return renders_; }
  static constexpr int listRenderLimit = 1000;

 private:
  friend class Composer;
  friend class StateBase;
  friend void detail::trackState(StateBase& state);
  friend void detail::notifyState(StateBase& state);

  struct Remembered {
    std::type_index type = typeid(void);
    std::shared_ptr<StateBase> state;
  };

  void track(StateBase& state);
  void dropState(StateBase* state);
  std::shared_ptr<StateBase> rememberState(
      const std::string& key, std::type_index type,
      const std::function<std::shared_ptr<StateBase>()>& factory);
  void notifyDirty();

  Composable composable_;
  std::function<void()> scheduler_;
  Node tree_;
  std::map<std::string, Remembered> remembered_;
  std::vector<StateBase*> dependencies_;
  std::vector<StateBase*> nextDependencies_;
  std::set<std::string> usedKeys_;
  bool dirty_ = true;
  bool rendering_ = false;
  bool scheduled_ = false;
  std::size_t renders_ = 0;
};

/// Composable builder passed to every composition function. Methods mirror
/// Jetpack Compose primitives.
class ST_COMPOSE_API Composer {
 public:
  void Text(const std::string& text, Modifier modifier = {});
  void Text(const std::string& text, TextStyle style, Modifier modifier = {});
  void Heading(const std::string& text, int level = 1, Modifier modifier = {});

  void Column(const Modifier& modifier, const std::function<void()>& body);
  void Column(const std::function<void()>& body, Modifier modifier = {});
  void Row(const Modifier& modifier, const std::function<void()>& body);
  void Row(const std::function<void()>& body, Modifier modifier = {});
  void Card(const Modifier& modifier, const std::function<void()>& body);
  void Card(const std::function<void()>& body, Modifier modifier = {});
  void Container(const Modifier& modifier, const std::function<void()>& body);
  void Container(const std::function<void()>& body, Modifier modifier = {});
  /// Vertically scrollable container that keeps its own scroll position.
  void Scroll(const Modifier& modifier, const std::function<void()>& body);
  void Scroll(const std::function<void()>& body, Modifier modifier = {});
  void Spacer(Modifier modifier = {});
  void Divider(Modifier modifier = {});

  void Button(const std::string& label, std::function<void()> onClick,
              Modifier modifier = {}, Variant variant = Variant::Primary,
              ButtonSize size = ButtonSize::Medium);
  void OutlineButton(const std::string& label, std::function<void()> onClick,
                     Modifier modifier = {}, Variant variant = Variant::Primary,
                     ButtonSize size = ButtonSize::Medium);
  void TextField(const std::string& value,
                 std::function<void(const std::string&)> onValueChange,
                 const std::string& placeholder = {}, Modifier modifier = {},
                 bool password = false);
  void TextArea(const std::string& value,
                std::function<void(const std::string&)> onValueChange,
                const std::string& placeholder = {}, Modifier modifier = {});
  void Checkbox(const std::string& label, bool checked,
                std::function<void(bool)> onCheckedChange,
                Modifier modifier = {});
  void IntegerField(int value, int minimum, int maximum,
                    std::function<void(int)> changed, Modifier modifier = {},
                    int step = 1);
  void Choice(const std::vector<std::string>& options, int selected,
              std::function<void(int)> onSelectionChange,
              Modifier modifier = {});
  void Badge(const std::string& text, Variant variant = Variant::Secondary,
             Modifier modifier = {});
  void Alert(const std::string& text, Variant variant = Variant::Info,
             Modifier modifier = {});
  void ProgressBar(int value, int maximum = 100,
                   Variant variant = Variant::Primary, Modifier modifier = {});
  void Table(
      const std::vector<std::string>& headers,
      const std::vector<std::vector<std::string>>& rows, Modifier modifier = {},
      int selectedRow = -1, std::function<void(int)> onRowSelected = {},
      bool multiSelect = false, const std::vector<int>& selectedRows = {},
      std::function<void(const std::vector<int>&)> onSelectionChanged = {},
      std::function<void(int)> onRowActivated = {});
  /// Tab strip. The caller renders the selected page body after the strip.
  void Tabs(const std::vector<std::string>& labels, int selected,
            std::function<void(int)> onSelectionChange, Modifier modifier = {});
  /// PNG/JPEG image rendered from encoded bytes.
  void Image(const std::string& encodedBytes, int width = 0, int height = 0,
             Modifier modifier = {});
  /// Native menu bar entries. Actions are attached to the active window.
  void Canvas(const DrawingSpec& spec, Modifier modifier = {});
  void OpenGLPanel(const OpenGLSpec& spec, Modifier modifier = {});
  void MenuBar(const std::vector<MenuSpec>& menus);
  /// Override the window/dialog theme for this and subsequent recompositions.
  void SetTheme(const Theme& theme);

  /// Remember a state cell scoped to the current container path. The key must
  /// be non-empty and unique within the current composition branch.
  template <class T>
  State<T> remember(const std::string& key, T initial) {
    if (key.empty())
      throw std::invalid_argument(
          "Composer::remember requires a non-empty key.");
    const std::string full =
        paths_.back().empty() ? key : paths_.back() + "/" + key;
    if (!owner_.usedKeys_.insert(full).second)
      throw std::logic_error("Composer::remember: duplicate key '" + full +
                             "'.");
    auto base = owner_.rememberState(full, std::type_index(typeid(T)), [&] {
      return std::make_shared<StateCell<T>>(std::move(initial));
    });
    return State<T>(std::static_pointer_cast<StateCell<T>>(base));
  }

 private:
  friend class Composition;
  Composer(Composition& owner, Node& root);
  void addNode(Node node);
  void pushContainer(NodeKind kind, const Modifier& modifier,
                     const std::function<void()>& body);

  Composition& owner_;
  std::vector<Node*> stack_;
  std::vector<std::string> paths_;
};

struct WindowOptions {
  std::string title = "simpleutils Compose";
  std::string appName = "simpleutilsCompose";
  int width = 980;
  int height = 760;
  int minWidth = 520;
  int minHeight = 400;
  bool resizable = true;
  bool center = true;
  bool scrollRoot = true;
  Theme theme = Theme::bootstrap();
  std::function<void()> onClose;
  std::function<bool()> onStart;
  /// When true, width and height describe the client area.
  bool sizeIsClient = false;
  /// Files dropped on the window (UTF-8 paths).
  std::function<void(const std::vector<std::string>&)> onFilesDropped;
};

/// Run the native application loop with the given composable window root.
/// Must be called from the main thread; throws if a native application already exists.
ST_COMPOSE_API int run(const WindowOptions& options,
                       Composition::Composable root, int argc, char** argv);

}  // namespace simpleutils::gui::compose
