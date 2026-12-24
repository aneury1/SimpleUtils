#include <algorithm>
#include <cctype>
#include <compose/Compose.hpp>
#include <vector>
using namespace simpleutils::gui::compose;
namespace {
struct Contact {
  std::string name, subtitle, initial;
};
const std::vector<Contact> people = {
    {"Maya Chen", "Design team", "MC"},
    {"Daniel Ruiz", "Engineering", "DR"},
    {"Studio group", "Project conversation", "SG"},
    {"Nora Blake", "Product planning", "NB"}};
using Message = std::pair<bool, std::string>;
using Threads = std::vector<std::vector<Message>>;
std::string lower(std::string s) {
  for (auto& ch : s)
    ch = char(std::tolower(static_cast<unsigned char>(ch)));
  return s;
}
}  // namespace
int main(int argc, char** argv) {
  WindowOptions o;
  o.title = "ChatDesk — Messaging workspace";
  o.width = 1120;
  o.height = 740;
  o.minWidth = 850;
  o.minHeight = 590;
  o.scrollRoot = false;
  o.theme.bodyBackground = "#111b21";
  o.theme.surface = "#ffffff";
  o.theme.bodyText = "#111b21";
  o.theme.mutedText = "#667781";
  o.theme.border = "#e9edef";
  o.theme.inputBackground = "#f0f2f5";
  o.theme.inputBorder = "#f0f2f5";
  o.theme.focusRing = "#00a884";
  return run(
      o,
      [](Composer& c) {
        auto selected = c.remember<int>("contact", 0);
        auto search = c.remember<std::string>("search", "");
        auto draft = c.remember<std::string>("draft", "");
        auto threads = c.remember<Threads>(
            "threads", {{{false, "Morning! Have a look at the new layout."},
                         {true, "Thanks. I will review it today."}},
                        {{false, "The build is ready for testing."}},
                        {{false, "Planning session starts tomorrow."}},
                        {{false, "Can we review the roadmap?"}}});
        auto send = [selected, draft, threads] {
          const auto body = draft.value();
          if (body.find_first_not_of(" \t\r\n") == std::string::npos)
            return;
          auto next = threads.value();
          next.at(static_cast<size_t>(selected.value()))
              .emplace_back(true, body);
          threads.set(std::move(next));
          draft.set("");
        };
        c.Row(Modifier().fill().gap(0), [&] {
          c.Column(
              Modifier()
                  .width(64)
                  .fillMaxHeight()
                  .background("#f0f2f5")
                  .padding(8)
                  .gap(16),
              [&] {
                c.Button(
                    "●", [search] { search.set(""); },
                    Modifier()
                        .size(46, 46)
                        .radius(23)
                        .background("#d9fdd3")
                        .textColor("#008069"),
                    Variant::Light);
                c.Text("Chats", TextStyle::Small);
                c.Spacer(Modifier().weight(1));
                c.Container(
                    Modifier()
                        .size(44, 44)
                        .radius(22)
                        .background("#008069")
                        .padding(10),
                    [&] { c.Text("AP", Modifier().textColor("#ffffff")); });
              });
          c.Column(
              Modifier()
                  .width(350)
                  .fillMaxHeight()
                  .background("#ffffff")
                  .padding(12)
                  .gap(10),
              [&] {
                c.Row(Modifier().fillMaxWidth().gap(8), [&] {
                  c.Heading("Chats", 2);
                  c.Spacer(Modifier().weight(1));
                  c.Button(
                      "+", [search] { search.set(""); },
                      Modifier().size(36, 36).background("#ffffff").textColor(
                          "#54656f"),
                      Variant::Light);
                });
                c.TextField(
                    search.get(),
                    [search](const std::string& v) { search.set(v); },
                    "Search or start a new chat",
                    Modifier().fillMaxWidth().radius(9));
                c.Row(Modifier().gap(6), [&] {
                  c.Button(
                      "All", [search] { search.set(""); },
                      Modifier().radius(18).background("#e7fce3").textColor(
                          "#008069"),
                      Variant::Light);
                  c.Button(
                      "Groups", [search] { search.set("group"); },
                      Modifier().radius(18).background("#f0f2f5").textColor(
                          "#54656f"),
                      Variant::Light);
                });
                c.Scroll(Modifier().fillMaxWidth().weight(1).gap(2), [&] {
                  for (size_t i = 0; i < people.size(); ++i) {
                    const auto& p = people[i];
                    if (lower(p.name + " " + p.subtitle)
                            .find(lower(search.get())) == std::string::npos)
                      continue;
                    const bool current = int(i) == selected.get();
                    const auto& thread = threads.get()[i];
                    c.Row(
                        Modifier()
                            .fillMaxWidth()
                            .background(current ? "#f0f2f5" : "#ffffff")
                            .radius(8)
                            .padding(6)
                            .gap(10),
                        [&] {
                          c.Button(
                              p.initial,
                              [selected, draft, i] {
                                selected.set(int(i));
                                draft.set("");
                              },
                              Modifier()
                                  .size(48, 48)
                                  .radius(24)
                                  .background(i % 2 ? "#dfe5e7" : "#d9fdd3")
                                  .textColor("#54656f"),
                              Variant::Light);
                          c.Column(Modifier().weight(1).gap(2), [&] {
                            c.Button(
                                p.name,
                                [selected, draft, i] {
                                  selected.set(int(i));
                                  draft.set("");
                                },
                                Modifier()
                                    .fillMaxWidth()
                                    .height(32)
                                    .textAlignLeft()
                                    .background(current ? "#f0f2f5" : "#ffffff")
                                    .textColor("#111b21"),
                                Variant::Light);
                            auto preview = thread.empty()
                                               ? p.subtitle
                                               : thread.back().second;
                            if (preview.size() > 32)
                              preview = preview.substr(0, 29) + "...";
                            c.Text(preview, TextStyle::Small,
                                   Modifier().textColor("#667781"));
                          });
                          c.Text("Today", TextStyle::Small,
                                 Modifier().textColor("#667781"));
                        });
                  }
                });
              });
          c.Column(
              Modifier().weight(1).fillMaxHeight().background("#efeae2").gap(0),
              [&] {
                const auto id = static_cast<size_t>(selected.get());
                c.Row(Modifier()
                          .fillMaxWidth()
                          .background("#f0f2f5")
                          .padding(10, 16)
                          .gap(12),
                      [&] {
                        c.Container(Modifier()
                                        .size(44, 44)
                                        .radius(22)
                                        .background("#d9fdd3")
                                        .padding(10),
                                    [&] { c.Text(people[id].initial); });
                        c.Column(Modifier().weight(1).gap(2), [&] {
                          c.Heading(people[id].name, 4);
                          c.Text(people[id].subtitle, TextStyle::Small);
                        });
                      });
                c.Scroll(
                    Modifier()
                        .fillMaxWidth()
                        .weight(1)
                        .background("#efeae2")
                        .padding(24)
                        .gap(8)
                        .key("thread" + std::to_string(id)),
                    [&] {
                      c.Row(Modifier().fillMaxWidth(), [&] {
                        c.Spacer(Modifier().weight(1));
                        c.Container(
                            Modifier().background("#ffffff").radius(8).padding(
                                8),
                            [&] { c.Text("TODAY", TextStyle::Small); });
                        c.Spacer(Modifier().weight(1));
                      });
                      for (const auto& message : threads.get()[id]) {
                        c.Row(Modifier().fillMaxWidth().gap(8), [&] {
                          if (message.first)
                            c.Spacer(Modifier().weight(1));
                          c.Container(
                              Modifier()
                                  .background(message.first ? "#d9fdd3"
                                                            : "#ffffff")
                                  .radius(8)
                                  .padding(8)
                                  .gap(4),
                              [&] {
                                c.Text(message.second, Modifier().width(280));
                                c.Row(Modifier().fillMaxWidth(), [&] {
                                  c.Spacer(Modifier().weight(1));
                                  c.Text(message.first ? "✓✓" : "",
                                         TextStyle::Small,
                                         Modifier().textColor("#53bdeb"));
                                });
                              });
                          if (!message.first)
                            c.Spacer(Modifier().weight(1));
                        });
                      }
                    });
                c.Row(Modifier()
                          .fillMaxWidth()
                          .background("#f0f2f5")
                          .padding(10, 16)
                          .gap(10),
                      [&] {
                        c.TextField(
                            draft.get(),
                            [draft](const std::string& v) { draft.set(v); },
                            "Type a message",
                            Modifier()
                                .weight(1)
                                .background("#ffffff")
                                .radius(9)
                                .onSubmit(send)
                                .key("draft"));
                        c.Button(
                            "➤", send,
                            Modifier()
                                .size(46, 46)
                                .radius(23)
                                .background("#008069")
                                .textColor("#ffffff")
                                .enabled(draft.get().find_first_not_of(
                                             " \t\r\n") != std::string::npos),
                            Variant::Success);
                      });
              });
        });
      },
      argc, argv);
}
