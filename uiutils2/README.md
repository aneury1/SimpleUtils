# uiutils 0.1.1

A C++17 UI SDK powered by wxWidgets. Three toolkit-independent public API
families coexist in one CMake target:

| API | Header | Namespace |
|---|---|---|
| Declarative Compose | `<compose/Compose.hpp>` | `simpleutils::gui::compose` |
| Native desktop | `<uiutils/desktop/Desktop.hpp>` | `simpleutils::gui::desktop` |
| Retained component tree | `<uiutils/retained/Application.hpp>` | `simpleutils::gui::retained` |

The umbrella header `<uiutils/uiutils.hpp>` includes all three. Prefer the
individual API headers in code to prevent namespace and component-name conflicts.

Compose retains modular components, cards, dialogs, images, themes, state,
timers, clocks and alarms. Desktop brings native frames, menus, forms,
tables, tabs, drawing, image handling, printing, progress, preferences
and timers into uiutils. The retained layer provides component lifecycle,
layouts, typed inputs, tables, theme propagation and modal windows.

The new modules migrate the user's previous SimpleTran GUI implementation;
they do not require SimpleTranCore. Money and date input value types in
the retained module are independent UI values, not fiscal domain models.

## Build and install

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DUIUTILS_BUILD_EXAMPLES=OFF -DUIUTILS_BUILD_TESTS=ON \
  -DCMAKE_PREFIX_PATH="$HOME/.local" -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --install build
```

Requires CMake 3.28+, C++17 and backendutils (CMake package
`SimpleUtils` 1.0, target `simpleutils::simpleutils`, including Message.h).
If a sibling backendutils source directory exists, CMake can also build it.
wxWidgets 3.2 is reused when installed, otherwise CMake fetches wxWidgets
v3.2.6 from GitHub by default. System GUI dependencies are still required.

### External application

```cmake
find_package(uiutils 0.1.1 CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE uiutils::uiutils)
```

The exported package resolves the backendutils and wxWidgets dependencies.
Both static and shared builds use the same target.

## Source layout

```text
include/compose/                        Declarative API and independent components
include/uiutils/desktop/                Native desktop, drawing, business themes and charts
include/uiutils/retained/               Component tree, inputs, tables and lifecycle
src/components/                         Declarative component definitions
src/core/                               State and reconciliation model
src/time/                               Timer, clock and alarm states
src/desktop/                            Shared desktop helpers
src/retained/                           Component lifecycle and typed values
src/backends/wx/                        Toolkit implementations
src/backends/wx/desktop/                Native widget implementations
src/backends/wx/retained/               Retained component backend
examples/                               Counter, themes, timers, clock and alarm
tests/                                  Headless tests
cmake/                                  Installed package config
```

The original seven business palettes are in
`<uiutils/desktop/BusinessTheme.hpp>`; the declarative presets and custom theme
API remain under `<compose/Themes.h>`. Existing Facturación Simple appearance
preferences use the business palettes unchanged. See [THEMES.md](THEMES.md),
[IMAGE.md](IMAGE.md), [TIME.md](TIME.md), and [MIGRATION.md](MIGRATION.md).
