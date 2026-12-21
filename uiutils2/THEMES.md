# uiutils — Theme system

C++17, with no toolkit types in the public theme API. The original Bootstrap 5
theme stays the default. Sixteen additional presets are delivered as independent
headers under `include/compose/themes/` (17 total).

## Install into the existing project

This is a source overlay for the modular uiutils2 repository, not a standalone
bundle of all dependencies. Copy `include/`, `src/`, `examples/ThemeGallery.cpp`
and the new image gallery header and tests into that repository. The included CMakeLists.txt is
based on the previous modular CMake file and adds ThemeGallery, ThemeTests and ImageTests.
Keep your existing backendutils, original examples, and `cmake/uiutilsConfig.cmake.in`.
If you maintain a different CMake file, just add the gallery/test targets as
appropriate; the existing recursive source discovery already picks up Theme.cpp.

```bash
cmake --fresh -S . -B build -DUIUTILS_BUILD_EXAMPLES=ON -DUIUTILS_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/ThemeGallery
```

The example output location depends on the parent CMake project and generator.

## Presets

Each factory is independently includable and returns a fresh, editable Theme:
`#include <compose/themes/Midnight.h>` or use the full catalog via
`#include <compose/Themes.h>` (also included by Compose.hpp).

| Header/factory | Appearance |
|---|---|
| Bootstrap5.h | Original Bootstrap 5 |
| Arctic.h | Ice blue, bright surfaces, rounded |
| Midnight.h | Deep navy, soft blue accents |
| Nordic.h | Cool cream and muted blue |
| Graphite.h | Dark neutral, compact |
| Ocean.h | Deep teal and cyan |
| Forest.h | Soft green and cream |
| Sandstone.h | Warm earth and terracotta |
| Rose.h | Pastel pink, generous corners |
| Lavender.h | Soft violet |
| Solar.h | Dark amber and gold |
| Slate.h | Compact blue-gray |
| HighContrastLight.h | Black/white, strong borders |
| HighContrastDark.h | Black, bright accents, strong borders |
| Terminal.h | Green on near-black, square |
| Coral.h | Warm coral and peach |
| Monochrome.h | Neutral and square |

Contrast-aware generated colors are checked for normal text pairs on the preset
surfaces. High Contrast presets are not a certification of full accessibility.

## Apply a theme to an entire window

```cpp
#include <compose/Compose.hpp>
using namespace simpleutils::gui::compose;

WindowOptions options;
options.theme = themes::Midnight();
// Equivalent: options.theme = Themes::get(ThemeId::Midnight);
// Equivalent: options.theme = Themes::byName("Midnight");
```

The theme is applied to the root and inherited by all descendants, including
declarative modal dialogs. There is no global application singleton required.
Separate windows can use different themes.

## Switch at runtime

Use the existing state/recomposition system. Call SetTheme at the beginning
of the root composable; it sets the whole window's theme, not a local subtree.

```cpp
int main(int argc, char** argv) {
    WindowOptions options;
    options.title = "Theme switch";
    options.theme = themes::Arctic();

    return run(options, [](Composer& c) {
        auto dark = c.remember<bool>("dark", false);
        c.SetTheme(dark.get() ? themes::Midnight() : themes::Arctic());

        c.Column(Modifier().padding(24).gap(12), [&] {
            c.Heading("Settings", 2);
            c.Checkbox("Dark mode", dark.get(), [dark](bool v) { dark.set(v); });
            c.Card(Modifier().fillMaxWidth(), [&] {
                c.Text("All default component styles inherit the current theme.");
            });
            c.Button("Toggle", [dark] { dark.set(!dark.get()); });
        });
    }, argc, argv);
}
```

For a selector with all presets, iterate `Themes::all()`. Every entry has
`id`, `name`, and `create()`. See the provided ThemeGallery.cpp for a fuller
example with Cards, tabs, dialogs, tables and editable state.

## Define your own theme

Place your factory in a new header, e.g. `include/compose/themes/MyCompany.h`.
You can start with any existing preset or use Theme::custom(name, dark).
Set your surface colors first, then generate the semantic palettes (so subtle
backgrounds and outline text are calculated using the correct surface).
`setAccent` derives base, hover, pressed, contrast text, subtle background,
subtle border, subtle text and outline text. It requires valid hex RGB
(`#RRGGBB` or `#RGB`).

```cpp
#pragma once
#include <compose/Theme.hpp>
namespace simpleutils::gui::compose::themes {
inline Theme MyCompany() {
    Theme t = Theme::custom("My Company", true);
    t.bodyBackground = "#101b27";
    t.surface = "#172737";
    t.surfaceAlt = "#22384b";
    t.bodyText = "#f4f8fc";
    t.mutedText = "#a9c1d6";
    t.border = "#415b70";
    t.focusRing = "#70c6fe";
    t.inputBackground = "#101b27";
    t.inputBorder = "#526e83";
    t.disabledBackground = "#263748";
    t.disabledBorder = "#415b70";
    t.disabledText = "#91a4b4";
    t.codeText = "#e0b3fa";
    t.cardShadow = "#000000";

    t.fontBody = 11;
    t.fontH2 = 22;
    t.radius = 12;
    t.radiusSmall = 6;
    t.radiusLarge = 20;
    t.cardPadding = 24;
    t.controlHeight = 42;
    t.tableRowHeight = 40;
    t.badgeRadius = 12;
    t.progressRadius = 8;
    t.setAccent(Variant::Primary, "#55b8ee")
     .setAccent(Variant::Secondary, "#a4b6ce")
     .setAccent(Variant::Success, "#6adbad")
     .setAccent(Variant::Danger, "#ff829c")
     .setAccent(Variant::Warning, "#ffd176")
     .setAccent(Variant::Info, "#71d7e9")
     .setAccent(Variant::Light, "#eaf4fb")
     .setAccent(Variant::Dark, "#344b60");
    return t;
}
}
```

Then use `options.theme = themes::MyCompany();` or
`c.SetTheme(themes::MyCompany());`. Custom factories need not be added to the
built-in catalog. If you want to make one selectable by name, include it in
your own application registry or extend Themes.h.

For precise control:
```cpp
auto t = themes::MyCompany();
auto p = t.palette(Variant::Primary);
p.hover = "#75c9f8";
p.active = "#8cd7ff";
p.contrast = "#101b27";
t.setPalette(Variant::Primary, p);
```

Theme is copyable and equality comparable so it can also be held directly in
`State<Theme>`. Set a new Theme value to trigger a re-render; do not mutate a
state's contents in place.

## Scope of styling

Timer, Clock and Alarm views inherit existing themed Text, Card, Button, Alert and ProgressBar tokens; see [TIME.md](TIME.md).

- Window/background, containers and scrolling areas: body and surface colors.
- Text/headings/code: font family, sizes, line height, body/muted/code colors.
- Cards: surface, radius, border, padding, shadow, semantic disabled colors.
- Buttons and outline buttons: semantic base/hover/pressed/contrast, sizes,
  shape, focus and disabled colors.
- Input widgets: surfaces, text, disabled colors, border and font.
- Badges, alerts and progress bars: semantic palettes, radius, padding, sizing.
- Tables and tabs: semantic selection, text, backgrounds, border and metrics.
- AlertDialog: inherited theme, including all composed inner controls.
- Dividers/spacers: border or inherited background. Explicit Modifier color,
  size, padding and gap values are still supported.
- Image: themed background, borders, rounded clipping and failure placeholders.
  Original image pixels are unchanged. See [IMAGE.md](IMAGE.md).
- Canvas: caller-provided drawing colors are unchanged. Use current Theme
  tokens in custom drawing callbacks.

Native title bars, scrollbars, popup menus, system file/message dialogs and
parts of native text/spin controls remain subject to the host OS/toolkit.
The fixed spacing:: constants are still available for application layouts;
component defaults are theme tokens, not automatic replacements for explicit
Modifier spacing. Use sensible positive size/typography settings. A custom
theme should verify text contrast after setting manual palette colors.

## Verification

ThemeTests checks all 17 factories and registry entries, 136 semantic
palettes, generated contrast pairs, custom overrides, invalid inputs, and
state-driven recomposition. ComponentSeparationTests remains part of the test
suite. The native wxWidgets build requires the existing project dependencies.
