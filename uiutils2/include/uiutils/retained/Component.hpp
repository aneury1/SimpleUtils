#pragma once
#include <algorithm>
#include <compose/Export.hpp>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <uiutils/retained/Values.hpp>
#include <uiutils/retained/interfaces/Backend.hpp>
#include <utility>
#include <vector>
namespace simpleutils::gui::retained {
enum class Kind {
  Window,
  Panel,
  Label,
  Button,
  Text,
  Password,
  CheckBox,
  Choice,
  Table,
  Separator
};
enum class Direction { Vertical, Horizontal };
struct Event {
  enum Type { Click, Edit, Select, Focus, Blur, Resize, Submit } type;
  std::string value{};
  int index = -1;
  Size size{};
  bool handled = false;
};
class UIUTILS_API Component {
  std::string identifier;
  Component* owner = nullptr;
  Backend* backend = nullptr;
  std::vector<std::unique_ptr<Component>> nodes;
  bool built = false, alive = false, visible = true, enabled = true;
  Theme theme;
  Style style;
  std::string caption;

 protected:
  void notify(Change what);

 public:
  Component() = default;
  Component(const Component&) = delete;
  Component& operator=(const Component&) = delete;
  virtual ~Component() = default;
  const auto& children() const noexcept { return nodes; }
  Component* parent() const noexcept { return owner; }
  const std::string& id() const noexcept { return identifier; }
  virtual Kind kind() const { return Kind::Panel; }
  virtual Direction direction() const { return Direction::Vertical; }
  virtual void build() {}
  virtual void buildChildren() {}
  virtual void onCreate() {}
  virtual void onDestroy() noexcept {}
  virtual void onRender() {}
  virtual void onResize(Size) {}
  virtual void onFocus() {}
  virtual void onBlur() {}
  virtual void onThemeChanged(const Theme&) {}
  virtual void onEvent(Event&) {}
  virtual bool validate() const;
  void dispatch(Event event);
  void mount(Backend& target);
  void unmount() noexcept;
  bool mounted() const noexcept { return alive; }
  Component& append(std::string name, std::unique_ptr<Component> node);
  template <class T, class... Args>
  T& add(std::string name, Args&&... args) {
    static_assert(std::is_base_of_v<Component, T>,
                  "T must derive from Component");
    return static_cast<T&>(append(
        std::move(name), std::make_unique<T>(std::forward<Args>(args)...)));
  }
  template <class T, class Configure>
  Component& child(std::string name, Configure configure) {
    configure(add<T>(std::move(name)));
    return *this;
  }
  template <class T = Component>
  T& find(const std::string& name) {
    for (const auto& item : nodes)
      if (item->id() == name)
        return dynamic_cast<T&>(*item);
    throw std::out_of_range("Componente desconocido: " + name);
  }
  const Theme& currentTheme() const { return theme; }
  void setTheme(const Theme& value);
  template <class T>
  void applyTheme() {
    static_assert(std::is_base_of_v<Theme, T>);
    T value;
    value.configure();
    setTheme(value);
  }
  const Style& currentStyle() const { return style; }
  void setStyle(Style value);
  void setSize(Size size);
  void setBackground(std::string color);
  void setForeground(std::string color);
  Component& role(Role r);
  Component& grow(int factor = 1);
  Component& padding(int pixels);
  Component& spacing(int pixels);
  Component& size(int width, int height) {
    setSize({width, height});
    return *this;
  }
  Component& background(std::string color) {
    setBackground(std::move(color));
    return *this;
  }
  Component& foreground(std::string color) {
    setForeground(std::move(color));
    return *this;
  }
  virtual void setText(std::string text);
  const std::string& getText() const { return caption; }
  Component& text(std::string value) {
    setText(std::move(value));
    return *this;
  }
  void show(bool value = true) {
    visible = value;
    notify(Change::State);
  }
  void hide() { show(false); }
  bool shown() const { return visible; }
  void enable(bool value = true) {
    enabled = value;
    notify(Change::State);
  }
  void disable() { enable(false); }
  bool isEnabled() const { return enabled; }
  void focus() { notify(Change::Focus); }
  void refresh() {
    onRender();
    notify(Change::Content);
  }
  virtual std::string hint() const { return {}; }
  virtual std::vector<std::string> headers() const { return {}; }
  virtual std::vector<std::vector<std::string>> cells() const { return {}; }
  virtual int selected() const { return -1; }
};
class Panel : public Component {};
class ScrollPanel : public Panel {};
class VerticalLayout : public Panel {};
class HorizontalLayout : public Panel {
 public:
  Direction direction() const override { return Direction::Horizontal; }
};
class UIUTILS_API Window : public Panel {
 public:
  Kind kind() const override { return Kind::Window; }
  void setTitle(std::string title) { setText(std::move(title)); }
  void close() { notify(Change::Close); }
  virtual bool onClose() { return true; }
};
class Label : public Component {
 public:
  Kind kind() const override { return Kind::Label; }
};
class Separator : public Component {
 public:
  Kind kind() const override { return Kind::Separator; }
};
class UIUTILS_API Button : public Component {
  std::function<void()> handler;
  bool primary = false;

 public:
  Kind kind() const override { return Kind::Button; }
  void onEvent(Event& event) override {
    if (event.type == Event::Click) {
      event.handled = true;
      onClick();
      if (handler)
        handler();
    }
  }
  virtual void onClick() {}
  Button& makeDefault() {
    primary = true;
    notify(Change::State);
    return *this;
  }
  bool isDefault() const { return primary; }
  Button& onClick(std::function<void()> callback) {
    handler = std::move(callback);
    return *this;
  }
  Button& text(std::string caption) {
    setText(std::move(caption));
    return *this;
  }
  Button& size(int w, int h) {
    setSize({w, h});
    return *this;
  }
  Button& role(Role r) {
    Component::role(r);
    return *this;
  }
  Button& background(std::string c) {
    setBackground(std::move(c));
    return *this;
  }
};
}  // namespace simpleutils::gui::retained
