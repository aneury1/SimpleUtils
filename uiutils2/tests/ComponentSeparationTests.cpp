#include <cassert>
#include <compose/Compose.hpp>
#include <compose/Drawing.hpp>
#include <iostream>

using namespace simpleutils::gui::compose;

const Node* findButton(const Node& node, const std::string& text) {
  if (node.kind == NodeKind::Button && node.text == text)
    return &node;
  for (const auto& child : node.children)
    if (auto* found = findButton(child, text))
      return found;
  return nullptr;
}

static void checkEveryComponent() {
  Composition all([](Composer& c) {
    c.SetTheme(Theme::bootstrap());
    c.Column(Modifier().key("column"), [&] {
      c.Row(Modifier().key("row"), [&] {
        c.Text("Text", Modifier().key("text"));
        c.Heading("Heading", 2, Modifier().key("heading"));
        c.Button("Button", [] {}, Modifier().key("button"));
        c.OutlineButton("Outline", [] {}, Modifier().key("outline"));
        c.Spacer(Modifier().key("spacer"));
      });
      c.Card(Modifier().key("card"), [&] {});
      c.ElevatedCard(Modifier().key("elevated"), [&] {});
      c.OutlinedCard(Modifier().key("outlined"), [&] {});
      c.Container(Modifier().key("container"), [&] {});
      c.Scroll(Modifier().key("scroll"), [&] {});
      c.Divider(Modifier().key("divider"));
      c.TextField(
          "value", [](const std::string&) {}, "", Modifier().key("field"));
      c.TextArea(
          "value", [](const std::string&) {}, "", Modifier().key("area"));
      c.Checkbox("check", true, [](bool) {}, Modifier().key("checkbox"));
      c.IntegerField(20, 0, 10, [](int) {}, Modifier().key("integer"));
      c.Choice({"First", "Second"}, 1, [](int) {}, Modifier().key("choice"));
      c.Badge("badge", Variant::Primary, Modifier().key("badge"));
      c.Alert("alert", Variant::Info, Modifier().key("alert"));
      c.ProgressBar(30, 100, Variant::Success, Modifier().key("progress"));
      c.Table({"Name"}, {{"Item"}}, Modifier().key("table"));
      c.Tabs({"One", "Two"}, 0, [](int) {}, Modifier().key("tabs"));
      c.Image("encoded", 32, 32, Modifier().key("image"));
      DrawingSpec drawing;
      drawing.draw = [](DrawScope&) {
      };
      c.Canvas(drawing, Modifier().key("canvas"));
    });
    c.MenuBar({MenuSpec{"File",
                        {MenuItem{"Open", [] {}, true, false, false, 0, {}}}}});
    AlertDialogOptions options;
    options.key = "dialog";
    c.AlertDialog("Title", "Text", [] {}, [] {}, options);
  });
  all.render();
  for (const char* key :
       {"column",  "row",   "text",     "heading",  "button",    "outline",
        "spacer",  "card",  "elevated", "outlined", "container", "scroll",
        "divider", "field", "area",     "checkbox", "integer",   "choice",
        "badge",   "alert", "progress", "table",    "tabs",      "image",
        "canvas",  "dialog"}) {
    assert(all.tree().find(key));
  }
  assert(all.tree().find("heading")->textStyle == TextStyle::Heading2);
  assert(all.tree().find("outline")->outline);
  assert(all.tree().find("area")->multiline);
  assert(all.tree().find("integer")->selected == 10);
  assert(all.tree().find("card")->cardOptions.variant == CardVariant::Legacy);
  assert(all.tree().find("elevated")->cardOptions.variant ==
         CardVariant::Elevated);
  assert(all.tree().find("outlined")->cardOptions.variant ==
         CardVariant::Outlined);
  assert(all.tree().find("canvas")->drawing);
  assert(all.tree().children.back().kind == NodeKind::MenuBar);
  assert(all.tree().dialogs.size() == 1);
}

int main() {
  checkEveryComponent();
  int confirmed = 0, dismissed = 0;
  State<bool> visible(false);
  State<int> count(0);
  Composition composition([&](Composer& c) {
    c.Card(Modifier().key("existing-card"), CardDefaults::elevated(), [&] {
      c.Button("Open", [visible] { visible.set(true); });
      if (visible.get()) {
        AlertDialogOptions options;
        options.key = "delete-item";
        options.icon = AlertDialogIcon::Warning;
        options.confirmLabel = "Remove";
        options.dismissLabel = "Cancel";
        options.confirmVariant = Variant::Danger;
        c.AlertDialog(
            "Remove item?", "Count: " + std::to_string(count.get()),
            [&] {
              ++dismissed;
              visible.set(false);
            },
            [&] {
              ++confirmed;
              visible.set(false);
            },
            options);
      }
      c.Text("Still in main layout", Modifier().key("main-text"));
    });
  });

  composition.render();
  assert(composition.tree().dialogs.empty());
  const auto* mainCard = composition.tree().find("existing-card");
  assert(mainCard && mainCard->children.size() == 2);
  assert(mainCard->cardOptions.variant == CardVariant::Elevated);
  findButton(*mainCard, "Open")->onClick();
  assert(composition.dirty());
  composition.render();
  assert(composition.tree().dialogs.size() == 1);
  const Node& dialog = composition.tree().dialogs.front();
  assert(dialog.kind == NodeKind::AlertDialog && dialog.key == "delete-item");
  assert(dialog.alertDialogOptions.icon == AlertDialogIcon::Warning);
  assert(dialog.alertDialogOptions.windowTitle == "Remove item?");
  assert(composition.tree().find("existing-card")->children.size() == 2);
  assert(findButton(dialog, "Remove")->variant == Variant::Danger);
  assert(findButton(dialog, "Cancel")->outline);
  count.set(1);
  assert(composition.dirty());
  composition.render();
  assert(composition.tree().dialogs.front().children[2].children[0].text ==
         "Count: 1");
  auto confirm =
      findButton(composition.tree().dialogs.front(), "Remove")->onClick;
  confirm();
  composition.render();
  assert(confirmed == 1 && dismissed == 0 &&
         composition.tree().dialogs.empty());
  visible.set(true);
  composition.render();
  auto dismiss = composition.tree().dialogs.front().onDismissRequest;
  dismiss();  // simulated native Escape / close
  composition.render();
  assert(dismissed == 1 && composition.tree().dialogs.empty());

  State<bool> customVisible(true);
  Composition custom([&](Composer& c) {
    c.Text("Main", Modifier().key("first"));
    if (customVisible.get()) {
      AlertDialogOptions options;
      options.key = "custom";
      options.dismissOnEscape = false;
      AlertDialogSlots slots;
      slots.icon = [&] {
        c.Badge("!", Variant::Warning);
      };
      slots.title = [&] {
        c.Heading("Edit", 3);
      };
      slots.text = [&] {
        auto value = c.remember<int>("local", 0);
        c.Text(std::to_string(value.get()), Modifier().key("value"));
        c.Button("Increment",
                 [value] { value.update([](int v) { return v + 1; }); });
      };
      slots.confirmButton = [&] {
        c.Button("Done", [customVisible] { customVisible.set(false); });
      };
      c.AlertDialog(
          options, [customVisible] { customVisible.set(false); }, slots);
    }
    c.Text("Second", Modifier().key("second"));
  });
  custom.render();
  assert(custom.tree().children.size() == 2);
  assert(custom.tree().find("value")->text == "0");
  assert(!custom.tree().dialogs[0].alertDialogOptions.dismissOnEscape);
  auto increment =
      findButton(custom.tree().dialogs.front(), "Increment")->onClick;
  increment();
  custom.render();
  assert(custom.tree().find("value")->text == "1");
  auto done = findButton(custom.tree().dialogs.front(), "Done")->onClick;
  done();
  custom.render();
  assert(custom.tree().dialogs.empty());
  customVisible.set(true);
  custom.render();
  assert(custom.tree().find("value")->text == "0");

  bool duplicateRejected = false;
  Composition invalid([](Composer& c) {
    c.AlertDialog("One", "Message", [] {}, [] {});
    c.AlertDialog("Two", "Message", [] {}, [] {});
  });
  try {
    invalid.render();
  } catch (const std::logic_error&) {
    duplicateRejected = true;
  }
  assert(duplicateRejected);

  std::cout << "All component APIs, composition, state, slots and Card "
               "regression checks passed\n";
}
