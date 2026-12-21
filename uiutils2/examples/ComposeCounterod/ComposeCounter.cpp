#include <compose/Compose.hpp>
#include "Strings.hpp"

using namespace simpleutils::gui::compose;
using simpleutils::Message;
namespace strings = counter::strings;

#include <compose/Compose.hpp>

using namespace simpleutils::gui::compose;

void ProjectCard(Composer& compose, const std::string& title,
                 const std::string& description,
                 std::function<void()> onClick = {}) {
  auto options = CardDefaults::elevated();

  options.cornerRadius = 20;
  options.colors = CardDefaults::cardColors("#F0F6FF",  // Container color
                                            "#223756"   // Content color
  );

  options.border = {1, "#D1DEF0"};

  options.elevation = CardDefaults::cardElevation(2,  // Default
                                                  6,  // Hovered
                                                  1,  // Pressed
                                                  4,  // Focused
                                                  0   // Disabled
  );

  compose.Card(
      Modifier().fillMaxWidth().padding(20).gap(12), options, onClick, [&] {
        auto saved = compose.remember<bool>("saved", false);

        compose.Row(Modifier().fillMaxWidth(), [&] {
          compose.Badge("ACTIVE", Variant::Success);

          compose.Spacer(Modifier().weight(1));

          compose.Button(
              saved.get() ? "Saved" : "Save",
              [saved] { saved.set(!saved.get()); }, Modifier().radius(12),
              Variant::Primary, ButtonSize::Small);
        });

        compose.Heading(title, 2);

        compose.Text(description, TextStyle::Body,
                     Modifier().textColor("#64748B"));

        compose.Divider();

        compose.ProgressBar(75, 100, Variant::Success);

        compose.Text("75% completed", TextStyle::Muted);
      });
}

void CompanyLogo(Composer& c) {
  c.ImageFile("", 180, 90, Modifier().radius(12).padding(4));
}

void Counter(Composer& ui) {
  // remember keeps the same counter when Compose calls this function again.
  auto count = ui.remember("count", 0);

  // Column stacks controls vertically. Row puts the buttons side by side.
  ui.Column(Modifier().padding(24).gap(16), [&] {
    // Reading state here tells Compose what to refresh when it changes.
    ui.Heading(Message::format(strings::kCounter, count.get()), 2);
    ui.Row(Modifier().gap(8), [&] {
      // Clicks happen later, so capture the shared state handle by value. ProjectCard(ui, "project", "ESte proyect necesit mas apoyo", [] {});
      ui.Button(Message::getString(strings::kIncrement),
                [count] { count.set(count.get() + 1); });
      ui.Button(
          "Decrement", [count] { count.set(count.get() - 1); }, Modifier(),
          Variant::Secondary);
      ui.OutlineButton(Message::getString(strings::kReset),
                       [count] { count.set(0); });
    });
    ui.Row(Modifier().gap(8), [&] {
      ui.Column(Modifier().padding(24).gap(16), [&] {
        ProjectCard(ui, "project", "ESte proyect necesit mas apoyo", [] {});
      });
      ui.Column(Modifier().padding(24).gap(16), [&] { CompanyLogo(ui); });
    });
    ui.Row(Modifier().gap(8), [&] { CompanyLogo(ui); });
  });
}

int main(int argc, char** argv) {
  // Load the example labels once, then open a window with Counter as its content.
  strings::registerStrings();
  WindowOptions window;
  window.title = Message::getString(strings::kTitle);
  window.width = window.minWidth = 380;
  window.height = window.minHeight = 220;
  return run(window, Counter, argc, argv);
}
