#include <stdexcept>
#include <type_traits>
#include <uiutils/desktop/Desktop.hpp>
#include <uiutils/retained/Application.hpp>
using namespace simpleutils::gui::retained;
namespace desktop = simpleutils::gui::desktop;
static void check(bool valid) {
  if (!valid)
    throw std::runtime_error("GUI contract failed");
}
class Headless final : public Backend {
 public:
  int alive = 0;
  void create(Component&) override { ++alive; }
  void update(Component&, Change) override {}
  void release(Component&) noexcept override { --alive; }
};
class Counter final : public Button {
 public:
  int clicks = 0;
  void onClick() override { ++clicks; }
};
class View final : public Window {
 public:
  void buildChildren() override {
    add<VerticalLayout>("panel")
        .padding(20)
        .spacing(12)
        .child<TextInput>("name",
                          [](auto& input) { input.placeholder("Nombre"); })
        .child<Counter>("count", [](auto& b) {
          b.text("Sumar").size(100, 40).role(Role::Primary);
        });
  }
};
int main() {
  static_assert(std::has_virtual_destructor_v<desktop::Widget>);
  static_assert(!std::is_copy_constructible_v<desktop::Widget>);
  static_assert(std::is_base_of_v<desktop::Widget, desktop::TextField>);
  desktop::Event close{};
  close.action = desktop::Action::Closing;
  close.veto();
  check(!close.vetoed);
  close.vetoable = true;
  close.veto();
  close.skip();
  check(close.vetoed && close.propagate);
  const desktop::Rect area(10, 20, 30, 40);
  check(area.contains({10, 20}) && !area.contains({40, 60}));
  check(desktop::codePoints("Adiós") == 5);
  check(core::Money::parse("-12.30").cents() == -1230);
  check(core::Date::parse("2024-02-29").valid());
  View root;
  Headless backend;
  root.mount(backend);
  auto& form = root.find<Panel>("panel");
  auto& button = form.find<Counter>("count");
  check(backend.alive == 4);
  button.dispatch({Event::Click});
  form.disable();
  button.dispatch({Event::Click});
  form.enable();
  check(button.clicks == 1);
  auto& qty = form.add<NumberInput<int>>("qty");
  qty.setValue(23);
  check(qty.getValue() == 23);
  qty.dispatch({Event::Edit, "invalid"});
  check(!root.validate());
  qty.dispatch({Event::Edit, "5"});
  check(root.validate());
  root.setTheme(Theme::midnight());
  check(qty.currentTheme().name == "Medianoche");
  auto& table = form.add<Table<int>>("list");
  table.column("N", [](int v) { return std::to_string(v); });
  table.setRows({2, 3});
  int selected = 0;
  table.onSelect([&](int n) { selected = n; });
  table.dispatch({Event::Select, "", 1});
  check(selected == 3 && table.cells()[0][0] == "2");
  bool duplicate = false;
  try {
    form.add<Panel>("list");
  } catch (const std::invalid_argument&) {
    duplicate = true;
  }
  check(duplicate);
  root.unmount();
  check(!backend.alive);
  root.mount(backend);
  check(backend.alive == 6);
  root.unmount();
}
