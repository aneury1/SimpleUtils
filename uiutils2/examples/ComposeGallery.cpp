#include "Strings.hpp"

#include <compose/Compose.hpp>

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace simpleutils::gui::compose;
using simpleutils::Message;
namespace strings = compose_sample::strings;

namespace {

std::string text(int id) {
  return Message::getString(id);
}

Composition::Composable gallery() {
  return [](Composer& compose) {
    // Remembered cells survive recomposition and release automatically when
    // the composable leaves the tree.
    State<int> count = compose.remember<int>("count", 0);
    State<std::string> name = compose.remember<std::string>("name", "");
    State<std::string> password = compose.remember<std::string>("password", "");
    State<std::string> notes = compose.remember<std::string>("notes", "");
    State<bool> subscribed = compose.remember<bool>("subscribed", true);
    State<int> plan = compose.remember<int>("plan", 0);
    State<int> selectedRow = compose.remember<int>("selectedRow", -1);
    State<std::string> lastAction =
        compose.remember<std::string>("lastAction", text(strings::kNone));

    const std::vector<std::string> plans = {text(strings::kPlanBasic),
                                            text(strings::kPlanPro),
                                            text(strings::kPlanEnterprise)};
    const int planIndex =
        std::max(0, std::min(plan.get(), static_cast<int>(plans.size()) - 1));
    const std::string who =
        name.get().empty() ? text(strings::kGreetingEmpty)
                           : Message::format(strings::kGreeting, name.get());
    const int progress = std::min(100, std::max(0, count.get()) * 10);

    const std::vector<std::vector<std::string>> rows = {
        {"P-101", "Teclado inalámbrico", "16", text(strings::kInStock)},
        {"P-102", "Auriculares USB", "8", text(strings::kLowStock)},
        {"P-103", "Estación de carga", "0", text(strings::kOutStock)},
        {"P-104", "Cámara HD", "4", text(strings::kLowStock)},
        {"P-105", "Adaptador USB-C", "23", text(strings::kInStock)},
    };
    const int rowIndex = selectedRow.get();
    const std::string rowLabel =
        rowIndex >= 0 && rowIndex < static_cast<int>(rows.size())
            ? rows[static_cast<std::size_t>(rowIndex)][0] + " · " +
                  rows[static_cast<std::size_t>(rowIndex)][1]
            : text(strings::kTableNone);
    const std::vector<std::string> headers = {
        text(strings::kColCode), text(strings::kColName),
        text(strings::kColStock), text(strings::kColStatus)};
    const std::string primary = text(strings::kPrimary);
    const std::string secondary = text(strings::kSecondary);
    const std::string success = text(strings::kSuccess);
    const std::string danger = text(strings::kDanger);
    const std::string warning = text(strings::kWarning);
    const std::string info = text(strings::kInfo);
    const std::string light = text(strings::kLight);
    const std::string dark = text(strings::kDark);

    compose.Column(
        Modifier().fillMaxWidth().padding(spacing::lg).gap(spacing::lg), [&] {
          compose.Row(Modifier().fillMaxWidth().gap(spacing::md), [&] {
            compose.Column(Modifier().weight(1).gap(spacing::xs), [&] {
              compose.Heading(text(strings::kTitle), 1);
              compose.Text(text(strings::kSubtitle), TextStyle::Lead);
            });
            compose.Badge(text(strings::kBadge), Variant::Primary);
          });

          compose.Row(Modifier().fillMaxWidth().gap(spacing::lg), [&] {
            compose.Card(Modifier().weight(2), [&] {
              compose.Column(Modifier().gap(spacing::md), [&] {
                compose.Heading(text(strings::kFormTitle), 4);
                compose.Text(who, TextStyle::Body);
                compose.TextField(
                    name.get(),
                    [name](const std::string& value) { name.set(value); },
                    text(strings::kNamePlaceholder), Modifier().fillMaxWidth());
                compose.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
                  compose.TextField(
                      password.get(),
                      [password](const std::string& value) {
                        password.set(value);
                      },
                      text(strings::kPasswordPlaceholder), Modifier().weight(1),
                      true);
                  compose.Choice(
                      plans, planIndex, [plan](int value) { plan.set(value); },
                      Modifier().weight(1));
                });
                compose.TextArea(
                    notes.get(),
                    [notes](const std::string& value) { notes.set(value); },
                    text(strings::kNotesPlaceholder),
                    Modifier().fillMaxWidth());
                compose.Checkbox(
                    Message::format(strings::kCheckboxState,
                                    subscribed.get() ? text(strings::kYes)
                                                     : text(strings::kNo)),
                    subscribed.get(),
                    [subscribed](bool value) { subscribed.set(value); });
                compose.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
                  compose.Button(text(strings::kIncrement),
                                 [count] { count.set(count.get() + 1); });
                  compose.OutlineButton(
                      text(strings::kReset), [count] { count.set(0); },
                      Modifier(), Variant::Secondary);
                  compose.Badge(Message::format(strings::kCounter, count.get()),
                                Variant::Dark);
                });
                compose.Text(
                    Message::format(strings::kPlanLabel,
                                    plans[static_cast<std::size_t>(planIndex)]),
                    TextStyle::Muted);
                compose.Text(Message::format(strings::kProgressLabel, progress),
                             TextStyle::Small);
                compose.ProgressBar(progress, 100, Variant::Success);
                compose.Alert(
                    Message::format(strings::kAlertSuccess, who, count.get()),
                    Variant::Success);
              });
            });

            compose.Card(Modifier().weight(1), [&] {
              compose.Column(Modifier().gap(spacing::md), [&] {
                compose.Heading(text(strings::kButtonsTitle), 5);
                compose.Text(text(strings::kAlertInfo), TextStyle::Muted);
                compose.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
                  compose.Button(
                      primary,
                      [lastAction, primary] { lastAction.set(primary); },
                      Modifier(), Variant::Primary);
                  compose.Button(
                      secondary,
                      [lastAction, secondary] { lastAction.set(secondary); },
                      Modifier(), Variant::Secondary);
                  compose.Button(
                      success,
                      [lastAction, success] { lastAction.set(success); },
                      Modifier(), Variant::Success);
                  compose.Button(
                      danger, [lastAction, danger] { lastAction.set(danger); },
                      Modifier(), Variant::Danger);
                });
                compose.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
                  compose.OutlineButton(
                      warning,
                      [lastAction, warning] { lastAction.set(warning); },
                      Modifier(), Variant::Warning);
                  compose.OutlineButton(
                      info, [lastAction, info] { lastAction.set(info); },
                      Modifier(), Variant::Info);
                  compose.Button(
                      light, [lastAction, light] { lastAction.set(light); },
                      Modifier(), Variant::Light);
                  compose.OutlineButton(
                      dark, [lastAction, dark] { lastAction.set(dark); },
                      Modifier(), Variant::Dark);
                });
                compose.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
                  compose.Button(
                      text(strings::kSmall), [] {}, Modifier(),
                      Variant::Primary, ButtonSize::Small);
                  compose.Button(
                      text(strings::kPrimary), [] {}, Modifier(),
                      Variant::Primary, ButtonSize::Medium);
                  compose.Button(
                      text(strings::kLarge), [] {}, Modifier(),
                      Variant::Success, ButtonSize::Large);
                });
                compose.Text(
                    Message::format(strings::kLastAction, lastAction.get()),
                    TextStyle::Small);
                compose.Divider();
                compose.Heading(text(strings::kBadgesTitle), 5);
                compose.Row(Modifier().gap(spacing::sm), [&] {
                  compose.Badge(text(strings::kBadgePrimary), Variant::Primary);
                  compose.Badge(text(strings::kBadgeSuccess), Variant::Success);
                  compose.Badge(text(strings::kBadgeWarning), Variant::Warning);
                  compose.Badge(text(strings::kBadgeDanger), Variant::Danger);
                });
                compose.Alert(text(strings::kAlertWarning), Variant::Warning);
                compose.Alert(text(strings::kAlertDanger), Variant::Danger);
              });
            });
          });

          compose.Card(Modifier().fillMaxWidth(), [&] {
            compose.Column(Modifier().gap(spacing::sm), [&] {
              compose.Row(Modifier().fillMaxWidth().gap(spacing::sm), [&] {
                compose.Heading(text(strings::kTableTitle), 4,
                                Modifier().weight(1));
                compose.Badge(Message::format(strings::kTableHint, rowLabel),
                              Variant::Secondary);
              });
              compose.Table(headers, rows, Modifier().fillMaxWidth(),
                            selectedRow.get(),
                            [selectedRow](int row) { selectedRow.set(row); });
            });
          });

          compose.Divider();
          compose.Text(text(strings::kFooter), TextStyle::Muted,
                       Modifier().fillMaxWidth());
        });
  };
}

}  // namespace

int main(int argc, char** argv) {
  try {
    strings::registerStrings();
    WindowOptions options;
    options.title = text(strings::kWindowTitle);
    options.width = 1120;
    options.height = 880;
    options.minWidth = 760;
    options.minHeight = 560;
    return run(options, gallery(), argc, argv);
  } catch (const std::exception& error) {
    std::cerr << "ComposeGallery: " << error.what() << '\n';
    return 1;
  }
}
