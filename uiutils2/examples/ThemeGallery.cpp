#include <compose/Compose.hpp>
#include "ThemeGalleryImage.h"

using namespace simpleutils::gui::compose;

int main(int argc, char** argv) {
  WindowOptions options;
  options.title = "uiutils Theme Gallery";
  options.width = 920;
  options.height = 760;
  options.theme = themes::Arctic();

  return run(
      options,
      [](Composer& c) {
        auto themeIndex = c.remember<int>("theme", 1);
        auto count = c.remember<int>("count", 42);
        auto checked = c.remember<bool>("checked", true);
        auto username = c.remember<std::string>("username", "Ada");
        auto text = c.remember<std::string>(
            "text", "Your notes stay when the theme changes.");
        auto tab = c.remember<int>("tab", 0);
        auto choice = c.remember<int>("choice", 0);
        auto selectedRow = c.remember<int>("row", 0);
        auto dialog = c.remember<bool>("dialog", false);

        const auto& catalog = Themes::all();
        std::vector<std::string> names;
        for (const auto& entry : catalog)
          names.emplace_back(entry.name);
        Theme active =
            catalog.at(static_cast<std::size_t>(themeIndex.get())).create();
        c.SetTheme(active);

        c.Column(Modifier().fillMaxWidth().padding(24).gap(16), [&] {
          c.Heading("Theme gallery", 1);
          c.Choice(
              names, themeIndex.get(),
              [themeIndex](int i) { themeIndex.set(i); },
              Modifier().fillMaxWidth());
          c.Text("Switch themes without losing field values or selection.",
                 TextStyle::Muted);
          c.Card(Modifier().fillMaxWidth(), CardDefaults::filled(), [&] {
            c.Column(Modifier().gap(12), [&] {
              c.Heading("Palette and typography", 2);
              c.Text("Body text / heading / code");
              c.Text("Theme::custom()", TextStyle::Code);
              c.Row(Modifier().gap(8), [&] {
                c.Badge("Primary", Variant::Primary);
                c.Badge("Success", Variant::Success);
                c.Badge("Warning", Variant::Warning);
                c.Badge("Danger", Variant::Danger);
                c.Badge("Info", Variant::Info);
              });
              c.Row(Modifier().gap(8), [&] {
                c.Button("Primary",
                         [count] { count.set((count.get() + 10) % 101); });
                c.OutlineButton("Secondary", [] {}, {}, Variant::Secondary);
                c.Button("Disabled", [] {}, Modifier().disabled());
              });
              c.ProgressBar(count.get(), 100, Variant::Primary);
            });
          });
          c.Card(Modifier().fillMaxWidth(), CardDefaults::filled(), [&] {
            c.Column(Modifier().gap(12), [&] {
              c.Heading("Images", 2);
              const auto source = ImageSource::bytes(galleryImageBytes());
              ImageOptions fit;
              fit.contentDescription = "Mountain landscape";
              fit.contentScale = ContentScale::Fit;
              ImageOptions crop = fit;
              crop.contentScale = ContentScale::Crop;
              ImageOptions missing;
              missing.placeholderText = "Image unavailable";
              c.Row(Modifier().gap(12), [&] {
                c.Column(Modifier().gap(4), [&] {
                  c.Text("Fit", TextStyle::Muted);
                  c.Image(source, fit, Modifier().size(180, 110));
                });
                c.Column(Modifier().gap(4), [&] {
                  c.Text("Crop", TextStyle::Muted);
                  c.Image(source, crop, Modifier().size(110, 110));
                });
                c.Column(Modifier().gap(4), [&] {
                  c.Text("Placeholder", TextStyle::Muted);
                  c.Image(ImageSource::bytes({}), missing,
                          Modifier().size(150, 110));
                });
              });
            });
          });
          c.ElevatedCard(Modifier().fillMaxWidth(), [&] {
            c.Column(Modifier().gap(12), [&] {
              c.Heading("Inputs", 2);
              c.TextField(
                  username.get(),
                  [username](const std::string& v) { username.set(v); }, "Name",
                  Modifier().fillMaxWidth());
              c.TextArea(
                  text.get(), [text](const std::string& v) { text.set(v); },
                  "Notes");
              c.Row(Modifier().gap(16), [&] {
                c.Checkbox("Enabled", checked.get(),
                           [checked](bool v) { checked.set(v); });
                c.IntegerField(count.get(), 0, 100,
                               [count](int v) { count.set(v); });
                c.Choice({"First", "Second", "Third"}, choice.get(),
                         [choice](int i) { choice.set(i); });
              });
            });
          });
          c.OutlinedCard(Modifier().fillMaxWidth(), [&] {
            c.Column(Modifier().gap(12), [&] {
              c.Tabs({"Overview", "Details", "Settings"}, tab.get(),
                     [tab](int i) { tab.set(i); });
              c.Table({"Name", "Status"},
                      {{"Build", "Ready"}, {"Test", "Pending"}},
                      Modifier().height(150).fillMaxWidth(), selectedRow.get(),
                      [selectedRow](int i) { selectedRow.set(i); });
              c.Alert("This alert inherits the active palette.", Variant::Info);
              c.Divider();
              c.Button("Open dialog", [dialog] { dialog.set(true); });
            });
          });
        });

        if (dialog.get()) {
          AlertDialogOptions opts;
          opts.icon = AlertDialogIcon::Question;
          opts.confirmLabel = "OK";
          opts.dismissLabel = "Cancel";
          c.AlertDialog(
              "Theme preview", "The declarative dialog uses the same theme.",
              [dialog] { dialog.set(false); }, [dialog] { dialog.set(false); },
              opts);
        }
      },
      argc, argv);
}
