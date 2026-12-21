#include <uiutils/retained/Component.hpp>
namespace simpleutils::gui::retained {
Theme Theme::ocean() {
  Theme t;
  t.name = "Océano";
  t.primary = "#0068B9";
  t.navy = "#092D52";
  t.background = "#EBF4FB";
  t.soft = "#DAEDFF";
  t.accent = t.primary;
  return t;
}
Theme Theme::forest() {
  Theme t;
  t.name = "Bosque";
  t.primary = "#09674F";
  t.navy = "#0B382F";
  t.background = "#EDF4ED";
  t.soft = "#D8F1E5";
  t.accent = t.primary;
  return t;
}
Theme Theme::terracotta() {
  Theme t;
  t.name = "Terracota";
  t.primary = "#A63F22";
  t.navy = "#47261F";
  t.background = "#FAF1E6";
  t.soft = "#FBE3D5";
  t.accent = t.primary;
  return t;
}
Theme Theme::midnight() {
  Theme t;
  t.name = "Medianoche";
  t.primary = "#6742CC";
  t.navy = "#15132A";
  t.background = "#100F20";
  t.surface = "#211F38";
  t.soft = "#3B3159";
  t.accent = "#D4C5FF";
  t.text = "#FAF8FF";
  t.muted = "#C5C0DB";
  return t;
}
void Component::mount(Backend& target) {
  if (backend)
    throw std::logic_error("El componente ya tiene un backend.");
  if (!built) {
    build();
    buildChildren();
    built = true;
  }
  backend = &target;
  try {
    backend->create(*this);
    onCreate();
    onThemeChanged(theme);
    onRender();
    for (auto& child : nodes)
      child->mount(target);
    alive = true;
    notify(Change::Layout);
  } catch (...) {
    unmount();
    throw;
  }
}
void Component::unmount() noexcept {
  if (!backend)
    return;
  for (auto i = nodes.rbegin(); i != nodes.rend(); ++i)
    (*i)->unmount();
  if (alive)
    onDestroy();
  alive = false;
  backend->release(*this);
  backend = nullptr;
}
Component& Component::append(std::string name,
                             std::unique_ptr<Component> node) {
  if (!node || name.empty() || node->mounted())
    throw std::invalid_argument("Componente inválido.");
  for (const auto& old : nodes)
    if (old->id() == name)
      throw std::invalid_argument("Identificador duplicado: " + name);
  node->owner = this;
  node->identifier = std::move(name);
  node->theme = theme;
  auto& child = *nodes.emplace_back(std::move(node));
  if (alive) {
    try {
      child.mount(*backend);
    } catch (...) {
      nodes.pop_back();
      throw;
    }
    notify(Change::Layout);
  }
  return child;
}
void Component::notify(Change w) {
  if (backend)
    backend->update(*this, w);
}
void Component::setText(std::string value) {
  if (caption != value) {
    caption = std::move(value);
    notify(Change::Content);
  }
}
void Component::setTheme(const Theme& t) {
  theme = t;
  onThemeChanged(theme);
  notify(Change::Style);
  for (auto& child : nodes)
    child->setTheme(theme);
}
void Component::setStyle(Style s) {
  style = std::move(s);
  notify(Change::Style);
  notify(Change::Layout);
}
void Component::setSize(Size s) {
  style.minimum = s;
  notify(Change::Layout);
}
void Component::setBackground(std::string color) {
  style.background = std::move(color);
  notify(Change::Style);
}
void Component::setForeground(std::string color) {
  style.foreground = std::move(color);
  notify(Change::Style);
}
Component& Component::role(Role r) {
  style.role = r;
  notify(Change::Style);
  return *this;
}
Component& Component::grow(int n) {
  style.grow = std::max(n, 0);
  notify(Change::Layout);
  return *this;
}
Component& Component::padding(int n) {
  style.padding = std::max(n, 0);
  notify(Change::Layout);
  return *this;
}
Component& Component::spacing(int n) {
  style.gap = std::max(n, 0);
  notify(Change::Layout);
  return *this;
}
bool Component::validate() const {
  return std::all_of(nodes.begin(), nodes.end(),
                     [](auto& n) { return n->validate(); });
}
void Component::dispatch(Event e) {
  for (auto* c = this; c; c = c->owner)
    if (!c->enabled || !c->visible)
      return;
  if (e.type == Event::Resize)
    onResize(e.size);
  if (e.type == Event::Focus)
    onFocus();
  if (e.type == Event::Blur)
    onBlur();
  for (auto* c = this; c && !e.handled; c = c->owner)
    c->onEvent(e);
}
}  // namespace simpleutils::gui::retained
