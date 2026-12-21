
#include <simpleutils/Message.h>
#include <compose/Compose.hpp>
#include <compose/Drawing.hpp>
#include <compose/Platform.hpp>
#include <compose/Printing.hpp>

#include <stdexcept>
#include <string>

using namespace simpleutils::gui::compose;
using simpleutils::Message;

namespace {
constexpr int kCounter = 9500;
constexpr int kAdd = 9501;
constexpr int kFixed = 9502;
constexpr int kTemporary = 9503;

int checkLine = 0;
void check(bool condition) {
  ++checkLine;
  if (!condition)
    throw std::runtime_error("Compose check failed at check #" +
                             std::to_string(checkLine));
}

template <class F>
void expectThrows(F&& action) {
  try {
    action();
  } catch (const std::exception&) {
    return;
  }
  throw std::runtime_error("Expected exception was not thrown");
}

const Node* firstOfKind(const Node& node, NodeKind kind) {
  if (node.kind == kind)
    return &node;
  for (const Node& child : node.children) {
    if (const Node* found = firstOfKind(child, kind))
      return found;
  }
  return nullptr;
}
}  // namespace

int main() {
  DrawingSpec drawing;
  drawing.draw = [](DrawScope&) {
  };
  std::string query;
  drawing.onEdit = [&](const std::string& value) {
    query = value;
  };
  bool submitted = false;
  Composition controls([&](Composer& ui) {
    ui.Canvas(drawing, Modifier().key("canvas"));
    ui.IntegerField(99, 1, 20, {}, Modifier().key("quantity"), 2);
    ui.TextField(
        "abc", {}, {},
        Modifier().key("field").readonly().autoFocus().maxLength(8).onSubmit(
            [&] { submitted = true; }));
  });
  controls.render();
  const auto& canvas = *controls.tree().find("canvas");
  check(canvas.kind == NodeKind::Drawing &&
        canvas.drawing->viewport == drawing.viewport);
  canvas.drawing->onEdit("facturación");
  check(query == "facturación");
  const auto& quantity = *controls.tree().find("quantity");
  check(quantity.selected == 20 && quantity.minimum == 1 && quantity.step == 2);
  const auto& field = *controls.tree().find("field");
  check(field.readOnly && field.modifier.focusInitially &&
        field.modifier.characterLimit == 8);
  field.modifier.submit();
  check(submitted);
  expectThrows([] {
    Composition invalid([](Composer& ui) { ui.Canvas({}); });
    invalid.render();
  });
  expectThrows([] {
    Composition invalid([](Composer& ui) { ui.IntegerField(1, 2, 1, {}); });
    invalid.render();
  });
  // Bootstrap design tokens and semantic palettes.
  const Theme theme = Theme::bootstrap();
  check(theme.bodyBackground.hex() == "#ffffff");
  check(theme.bodyText.hex() == "#212529");
  check(theme.border.hex() == "#dee2e6");
  check(theme.radius == 6);
  check(spacing::md == 16 && spacing::lg == 24);
  check(theme.palette(Variant::Primary).base.hex() == "#0d6efd");
  check(theme.palette(Variant::Danger).base.hex() == "#dc3545");
  check(theme.palette(Variant::Success).base.hex() == "#198754");
  check(theme.palette(Variant::Dark).base.hex() == "#212529");
  const VariantPalette warning = theme.palette(Variant::Warning);
  check(warning.contrast.hex() == "#000000" &&
        warning.subtleBackground.hex() == "#fff3cd");

  Message::registerStrings({
      {kCounter, "Contador: {0}"},
      {kAdd, "Sumar"},
      {kFixed, "Valor: {0}"},
      {kTemporary, "Temporal: {0}"},
  });

  int renders = 0;
  Composition counter([&](Composer& compose) {
    ++renders;
    State<int> count = compose.remember<int>("count", 0);
    compose.Column(Modifier().key("layout").gap(spacing::sm), [&] {
      compose.Text(Message::format(kCounter, count.get()), TextStyle::Heading4,
                   Modifier().key("counter"));
      compose.Button(
          Message::getString(kAdd), [count] { count.set(count.get() + 1); },
          Modifier().key("add"), Variant::Primary);
    });
  });
  check(detail::currentComposition() == nullptr);
  counter.render();
  check(renders == 1 && counter.renderCount() == 1 && !counter.dirty());
  check(counter.tree().kind == NodeKind::Column &&
        counter.tree().key == "root");
  check(counter.tree().children.size() == 1);
  const Node* layout = counter.tree().find("layout");
  check(layout && layout->kind == NodeKind::Column &&
        layout->modifier.gapPx == spacing::sm);
  check(layout->children.size() == 2);
  const Node* label = counter.tree().find("counter");
  check(label && label->kind == NodeKind::Text &&
        label->text == "Contador: 0" &&
        label->textStyle == TextStyle::Heading4);
  const Node* button = counter.tree().find("add");
  check(button && button->kind == NodeKind::Button && button->text == "Sumar" &&
        button->onClick);

  button->onClick();
  check(counter.dirty() && renders == 1);
  counter.render();
  check(renders == 2 && counter.tree().find("counter")->text == "Contador: 1");
  check(Message::getString(kAdd) == "Sumar");

  // Re-registering a string resource refreshes after invalidation.
  Message::registerString(kAdd, "Incrementar");
  counter.invalidate();
  counter.render();
  check(counter.tree().find("add")->text == "Incrementar");

  // A synchronous scheduler recomposes immediately after the event handler.
  counter.setScheduler([&] { counter.render(); });
  const Node* clickable = counter.tree().find("add");
  clickable->onClick();
  check(!counter.dirty() && counter.renderCount() == 4 &&
        counter.tree().find("counter")->text == "Contador: 2");

  // Remembered keys are scoped to their container branch.
  Composition scoped([](Composer& compose) {
    compose.Row(Modifier().key("left"), [&] {
      State<int> value = compose.remember<int>("value", 1);
      compose.Text("A" + std::to_string(value.get()));
    });
    compose.Row(Modifier().key("right"), [&] {
      State<int> value = compose.remember<int>("value", 2);
      compose.Text("B" + std::to_string(value.get()));
    });
  });
  scoped.render();
  check(scoped.tree().find("left")->children[0].text == "A1");
  check(scoped.tree().find("right")->children[0].text == "B2");

  // Duplicate and mistyped remembered keys are rejected.
  Composition duplicate([](Composer& compose) {
    (void)compose.remember<int>("same", 1);
    (void)compose.remember<int>("same", 2);
  });
  expectThrows([&] { duplicate.render(); });
  check(duplicate.renderCount() == 0);

  Composition mistyped([](Composer& compose) {
    (void)compose.remember<int>("value", 1);
    (void)compose.remember<std::string>("value", "text");
  });
  expectThrows([&] { mistyped.render(); });

  // A state cell survives while its branch is live and is recreated after the
  // branch leaves the description tree.
  State<bool> show(true);
  State<int> temporary;
  Composition branch([&](Composer& compose) {
    if (show.get()) {
      temporary = compose.remember<int>("temp", 7);
      compose.Text(Message::format(kTemporary, temporary.get()));
    }
    compose.Text(Message::format(kFixed, 1));
  });
  branch.render();
  check(branch.tree().children.size() == 2 && temporary.get() == 7);
  temporary.set(42);
  check(branch.dirty());
  branch.render();
  check(temporary.get() == 42 &&
        branch.tree().children[0].text == "Temporal: 42");
  show.set(false);
  branch.render();
  check(branch.tree().children.size() == 1 &&
        branch.tree().children[0].text == "Valor: 1");
  show.set(true);
  branch.render();
  check(branch.tree().children[0].text == "Temporal: 7");

  // A state destroyed while a composition depends on it detaches cleanly.
  {
    State<int> live(1);
    int reads = 0;
    Composition watcher([&](Composer& compose) {
      ++reads;
      compose.Text(Message::format(kFixed, live.get()));
    });
    watcher.render();
    live.set(5);
    watcher.render();
    check(reads == 2 && watcher.tree().children[0].text == "Valor: 5");
  }

  // A state written during render triggers another pass until stable.
  State<int> retryCount(0);
  int passes = 0;
  Composition retrying([&](Composer& compose) {
    ++passes;
    const int value = retryCount.get();
    if (value < 2)
      retryCount.set(value + 1);
    compose.Text(Message::format(kFixed, retryCount.get()));
  });
  retrying.render();
  check(passes == 3 && retrying.renderCount() == 1);
  check(retrying.tree().children[0].text == "Valor: 2");

  // A composable that writes state on every pass is stopped with an error.
  State<int> endless(0);
  Composition unstable([&](Composer& compose) {
    const int value = endless.get();
    endless.set(value + 1);
    compose.Text("loop");
  });
  expectThrows([&] { unstable.render(); });
  check(unstable.dirty());

  // Every Compose-style primitive maps to the expected description node.
  Composition every([](Composer& compose) {
    compose.Column(Modifier().key("col").gap(8).padding(spacing::md), [&] {
      compose.Heading("Title", 1, Modifier().key("heading"));
      compose.Text("Lead", TextStyle::Lead, Modifier().key("lead"));
      compose.Row(Modifier().key("row"), [&] {
        compose.Button(
            "Run", [] {}, Modifier().key("button"), Variant::Danger,
            ButtonSize::Large);
        compose.OutlineButton(
            "Back", [] {}, Modifier().key("outline"), Variant::Success,
            ButtonSize::Small);
      });
      compose.Card(Modifier().key("card"), [&] {
        compose.TextField(
            "secret", [](const std::string&) {}, "hint",
            Modifier().key("input"), true);
      });
      compose.Container(Modifier().key("container"), [&] {
        compose.TextArea(
            "notes", [](const std::string&) {}, "placeholder",
            Modifier().key("area"));
      });
      compose.Spacer(Modifier().key("spacer").size(4, 5));
      compose.Divider(Modifier().key("divider"));
      compose.Checkbox(
          "Enabled", true, [](bool) {}, Modifier().key("checkbox"));
      compose.Choice({"One", "Two"}, 1, [](int) {}, Modifier().key("choice"));
      compose.Badge("New", Variant::Warning, Modifier().key("badge"));
      compose.Alert("Careful", Variant::Danger, Modifier().key("alert"));
      compose.ProgressBar(30, 60, Variant::Info, Modifier().key("progress"));
      compose.Table({"H1", "H2"}, {{"a", "b"}}, Modifier().key("table"), 0,
                    [](int) {});
    });
  });
  every.render();
  const Node* column = every.tree().find("col");
  check(column && column->modifier.hasPadding &&
        column->modifier.paddingValue.top == spacing::md);
  check(column->children.size() == 13);
  check(every.tree().find("heading")->kind == NodeKind::Text &&
        every.tree().find("heading")->textStyle == TextStyle::Heading1);
  check(every.tree().find("lead")->textStyle == TextStyle::Lead);
  const Node* row = every.tree().find("row");
  check(row && row->kind == NodeKind::Row && row->children.size() == 2);
  check(every.tree().find("button")->outline == false &&
        every.tree().find("button")->variant == Variant::Danger &&
        every.tree().find("button")->buttonSize == ButtonSize::Large);
  check(every.tree().find("outline")->outline == true &&
        every.tree().find("outline")->buttonSize == ButtonSize::Small);
  const Node* input = every.tree().find("input");
  check(input && input->kind == NodeKind::TextField &&
        input->value == "secret" && input->placeholder == "hint" &&
        input->password && !input->multiline);
  const Node* area = every.tree().find("area");
  check(area && area->kind == NodeKind::TextField && area->multiline &&
        !area->password);
  const Node* spacer = every.tree().find("spacer");
  check(spacer && spacer->modifier.widthPx == 4 &&
        spacer->modifier.heightPx == 5);
  check(every.tree().find("divider")->kind == NodeKind::Divider);
  check(every.tree().find("checkbox")->checked &&
        every.tree().find("checkbox")->onCheckedChange);
  check(every.tree().find("choice")->selected == 1 &&
        every.tree().find("choice")->options.size() == 2);
  check(every.tree().find("badge")->variant == Variant::Warning);
  check(every.tree().find("alert")->variant == Variant::Danger);
  check(every.tree().find("progress")->progress == 30 &&
        every.tree().find("progress")->progressMax == 60);
  const Node* table = every.tree().find("table");
  check(table && table->kind == NodeKind::Table && table->selectedRow == 0 &&
        table->headers.size() == 2 && table->rows.size() == 1 &&
        table->onRowSelected);
  check(firstOfKind(every.tree(), NodeKind::Table) == table);
  check(every.renderCount() == 1);

  // Extended controls: scroll, tabs, images, menus and per-node theme overrides.
  State<int> tabIndex(1);
  State<int> pickedRow(-1);
  Composition extended([&](Composer& compose) {
    Theme custom = Theme::bootstrap();
    custom.bodyBackground = Color{"#101521"};
    custom.fontFamily = "DejaVu Sans";
    compose.SetTheme(custom);
    compose.Column(Modifier().key("page").gap(4), [&] {
      compose.Tabs(
          {"Uno", "Dos"}, tabIndex.get(),
          [tabIndex](int value) { tabIndex.set(value); },
          Modifier().key("tabs"));
      compose.Scroll(Modifier().key("scroll").height(120), [&] {
        compose.Text("Contenido desplazable", Modifier().key("inside"));
      });
      compose.Image(std::string("\x89PNG\r\n\x1a\n", 8), 24, 24,
                    Modifier().key("image"));
      compose.MenuBar({MenuSpec{
          "Aplicación",
          {MenuItem{"Inicio", [] {}, true, false, false, 1, {}},
           MenuItem{"", {}, true, true, false, 0, {}},
           MenuItem{"Submenú",
                    {},
                    true,
                    false,
                    false,
                    2,
                    {MenuItem{"Opción", [] {}, true, false, false, 3, {}}}}}}});
      compose.Table(
          {"A", "B"}, {{"1", "2"}, {"3", "4"}}, Modifier().key("multi"), -1, {},
          true, {0, 1}, [](const std::vector<int>&) {},
          [pickedRow](int row) { pickedRow.set(row); });
      compose.Alert("Aviso", Variant::Warning, Modifier().key("warning"));
      compose.Button(
          "Danger", [] {}, Modifier().key("danger"), Variant::Danger);
      compose.OutlineButton(
          "Light", [] {}, Modifier().key("light"), Variant::Light);
    });
  });
  extended.render();
  check(extended.tree().hasTheme &&
        extended.tree().theme.bodyBackground.hex() == "#101521" &&
        extended.tree().theme.fontFamily == "DejaVu Sans");
  const Node* tabs = extended.tree().find("tabs");
  check(tabs && tabs->kind == NodeKind::Tabs && tabs->selected == 1 &&
        tabs->onSelectionChange);
  check(extended.tree().find("scroll")->kind == NodeKind::Scroll);
  check(extended.tree().find("image")->kind == NodeKind::Image &&
        extended.tree().find("image")->imageWidth == 24 &&
        extended.tree().find("image")->binary.size() == 8);
  const Node* menu = firstOfKind(extended.tree(), NodeKind::MenuBar);
  check(menu && menu->menus.size() == 1 &&
        menu->menus[0].title == "Aplicación");
  check(menu->menus[0].items.size() == 3 && menu->menus[0].items[1].separator &&
        menu->menus[0].items[2].children.size() == 1);
  const Node* multi = extended.tree().find("multi");
  check(multi && multi->multiSelect && multi->selectedRows.size() == 2 &&
        multi->onRowActivated && multi->onSelectionChanged);
  multi->onRowActivated(0);
  check(pickedRow.get() == 0);
  tabs->onSelectionChange(0);
  check(tabIndex.get() == 0 && extended.dirty());
  extended.render();
  check(extended.tree().find("tabs")->selected == 0);

  // Dialog and printing options expose toolkit-free defaults.
  DialogOptions dialogOptions;
  check(dialogOptions.width == 560 && dialogOptions.height == 460 &&
        dialogOptions.resizable && !dialogOptions.scrollRoot);
  WindowOptions windowOptions;
  check(windowOptions.scrollRoot && windowOptions.width == 980 &&
        windowOptions.theme.bodyBackground.hex() == "#ffffff");
  PrintOptions printOptions;
  check(printOptions.prompt && printOptions.copies == 1 &&
        printOptions.paperWidthMillimeters == 0);
  check(PixelRect{1, 2, 3, 4}.x == 1 && PageMetrics{}.dpiX == 0);
  check(platform::lower("HOLA") == "hola" && platform::upper("abc") == "ABC" &&
        platform::trim("  texto \t") == "texto");

  // A null composable produces a valid empty root.
  Composition empty;
  empty.render();
  check(empty.tree().kind == NodeKind::Column && empty.tree().key == "root" &&
        empty.tree().children.empty());

  return 0;
}
