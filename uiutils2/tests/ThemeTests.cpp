#include <cassert>
#include <compose/Compose.hpp>
#include <iostream>
#include <set>

using namespace simpleutils::gui::compose;

int main() {
  const auto& entries = Themes::all();
  assert(entries.size() == 17);
  std::set<std::string> names;
  std::set<std::string> primaryColors;
  for (const auto& entry : entries) {
    const Theme t = entry.create();
    assert(t.name == entry.name);
    assert(names.insert(t.name).second);
    assert(Themes::get(entry.id) == t);
    assert(Themes::byName(entry.name) == t);
    assert(t.radius >= 0 && t.fontBody > 0 && t.controlHeight > 0);
    primaryColors.insert(t.palette(Variant::Primary).base.hex());
    if (entry.id != ThemeId::Bootstrap5) {
      assert(Theme::contrastRatio(t.bodyText, t.bodyBackground) >= 4.5);
      assert(Theme::contrastRatio(t.bodyText, t.surface) >= 4.5);
      assert(Theme::contrastRatio(t.mutedText, t.surface) >= 4.5);
    }
    for (int i = 0; i < 8; ++i) {
      const VariantPalette p = t.palette(static_cast<Variant>(i));
      assert(!p.base.empty() && !p.hover.empty() && !p.active.empty() &&
             !p.contrast.empty() && !p.subtleBackground.empty() &&
             !p.subtleBorder.empty() && !p.subtleText.empty() &&
             !p.border.empty());
      if (entry.id != ThemeId::Bootstrap5) {
        for (const Color& background : {p.base, p.hover, p.active})
          assert(Theme::contrastRatio(background, p.contrast) >= 4.5);
        assert(Theme::contrastRatio(p.subtleBackground, p.subtleText) >= 4.5);
        assert(Theme::contrastRatio(t.surface, p.outlineText) >= 4.5);
      }
    }
  }
  assert(primaryColors.size() == entries.size());
  assert(Theme::bootstrap().palette(Variant::Primary).base == Color("#0d6efd"));
  Theme custom = Theme::custom("Company", true);
  custom.radius = 24;
  custom.setAccent(Variant::Primary, "#a2b9ec");
  assert(custom.palette(Variant::Primary).base == Color("#a2b9ec"));
  VariantPalette p = custom.palette(Variant::Primary);
  p.base = "#8877ee";
  custom.setPalette(Variant::Primary, p);
  assert(custom.palette(Variant::Primary) == p);
  auto changed = custom;
  changed.cardPadding++;
  assert(changed != custom);
  bool invalid = false;
  try {
    custom.setAccent(Variant::Primary, "invalid");
  } catch (const std::invalid_argument&) {
    invalid = true;
  }
  assert(invalid && custom.palette(Variant::Primary) == p);
  invalid = false;
  try {
    (void)Themes::byName("Missing");
  } catch (const std::invalid_argument&) {
    invalid = true;
  }
  assert(invalid);

  State<Theme> theme(themes::Arctic());
  State<int> count(9);
  Composition composition([&](Composer& c) {
    c.SetTheme(theme.get());
    c.Button(
        std::to_string(count.get()), [count] { count.set(count.get() + 1); },
        Modifier().key("counter"));
  });
  composition.render();
  assert(composition.tree().theme.name == "Arctic");
  assert(composition.tree().find("counter")->text == "9");
  theme.set(themes::Midnight());
  assert(composition.dirty());
  composition.render();
  assert(composition.tree().hasTheme &&
         composition.tree().theme == themes::Midnight());
  assert(composition.tree().find("counter")->text == "9");
  theme.set(themes::Midnight());
  assert(!composition.dirty());
  auto callback = composition.tree().find("counter")->onClick;
  callback();
  composition.render();
  assert(composition.tree().find("counter")->text == "10");
  assert(composition.tree().theme.name == "Midnight");
  std::cout << "Theme tests passed: 17 presets, 136 palettes, custom palette "
               "and live composition switch\n";
}
