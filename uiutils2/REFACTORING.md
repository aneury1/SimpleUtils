# uiutils — modular component architecture

This source update is based on the existing uiutils source package, including
the latest Card styles and declarative AlertDialog implementation. It reorganizes
the library without changing the ordinary application-level Composer syntax or
CMake target name (`uiutils::uiutils`).

## Installation

Extract the archive into the existing `SimpleUtils/uiutils2/` directory and
replace the matching source/header files. Keep the existing root CMake files,
backendutils repository, examples, and tests. The archive is a source overlay,
not the complete SimpleUtils repository.

The old `src/backends/wx/DrawingControl.inc` is no longer used: its implementation
is now in `src/backends/wx/components/Canvas.cpp`. Remove that obsolete file if
it exists. The old `src/Compose.cpp` is a small compatibility translation unit;
all implementation lives under `src/core/` and `src/components/`.

The existing CMake recursive glob already discovers the new files:

```cmake
file(GLOB_RECURSE UIUTILS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
file(GLOB_RECURSE UIUTILS_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
)
```

If you use an explicit source list, update it to include the new source files
instead. Do not retain the old monolithic implementation alongside them.
No new third-party dependencies have been introduced.

From the SimpleUtils repository root:

```bash
cmake --fresh -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Recompile applications that consume uiutils: the source-level facade preserves
ordinary calls, but the refactor changes the C++ class layout and symbol
ownership. Previously compiled binaries must not be mixed with the new SDK.

## Directory structure

```text
include/compose/
├── Compose.hpp                   # Public umbrella
├── Composer.h                    # Composes the stateless component capabilities
├── Composition.h                 # Render lifecycle and state tracking
├── State.h                       # Observable values
├── Node.h                        # Toolkit-independent description tree
├── Modifier.h                    # Layout and style modifiers
├── Window.h                      # Application entry point and options
├── Theme.hpp                     # Theme tokens
├── components/
│   ├── Card.h
│   ├── ElevatedCard.h
│   ├── OutlinedCard.h
│   ├── AlertDialog.h
│   ├── Button.h
│   ├── OutlineButton.h
│   ├── Text.h
│   ├── TextField.h
│   └── ...                       # 27 component-specific headers
├── Platform.hpp                  # Platform service umbrella
├── platform/
│   ├── Dialogs.h
│   ├── ImageData.h
│   ├── Preferences.h
│   └── ...
├── Drawing.hpp
└── Printing.hpp

src/
├── Compose.cpp                   # Compatibility translation unit
├── Theme.cpp
├── core/
│   ├── Composition.cpp
│   ├── Composer.cpp
│   └── State.cpp
├── components/                   # 27 component API implementations
│   ├── Card.cpp
│   ├── AlertDialog.cpp
│   ├── Button.cpp
│   └── ...
└── backends/wx/
    ├── ComposeBackend.cpp        # Application loop and frame lifecycle
    ├── Reconciler.h/.cpp          # Synchronize node trees with native controls
    ├── Element.h                 # Native ownership and leaf adapter
    ├── ElementFactory.cpp        # NodeKind -> renderer dispatch
    ├── WxCommon.h/.cpp            # Shared colors, text, drawing and sizing
    ├── CardSurface.h/.cpp         # Rounded surfaces, interaction and shadows
    ├── DialogContext.h/.cpp       # Modal parent and dialog stack
    ├── PlatformDialog.cpp        # Imperative custom dialogs
    ├── PlatformDialogs.cpp       # Message, prompt, select and file dialogs
    ├── ComposeDrawing.cpp        # Printing implementation
    ├── components/
    │   ├── Card.h/.cpp            # Card styling and native creation
    │   ├── AlertDialog.h/.cpp     # Declarative modal window and session
    │   ├── Button.h/.cpp          # Native button renderer
    │   ├── Text.h/.cpp            # Native text renderer
    │   ├── Container.h/.cpp       # Shared layout renderer
    │   └── ...
    └── platform/
        ├── ImageData.cpp
        ├── Preferences.cpp
        ├── ProgressDialog.cpp
        └── ...
tests/
└── ComponentSeparationTests.cpp
```

## Component responsibilities

Each public component has its own `.h` and `.cpp`:
`Alert`, `AlertDialog`, `Badge`, `Button`, `Canvas`, `Card`, `Checkbox`,
`Choice`, `Column`, `Container`, `Divider`, `ElevatedCard`, `Heading`,
`Image`, `IntegerField`, `MenuBar`, `OutlineButton`, `OutlinedCard`,
`ProgressBar`, `Row`, `Scroll`, `Spacer`, `Table`, `Tabs`,
`Text`, `TextArea`, and `TextField`.

Component implementations build toolkit-independent nodes. The Composer facade
combines stateless component capabilities, preserving the original method names
and overloads. Native renderer classes are private to the wxWidgets backend,
exposed through narrow factory interfaces. No public GUI header depends on
wxWidgets.

Related controls share the native implementation rather than duplicating it:

| API components | Native renderer |
| --- | --- |
| Text, Heading | Text |
| Button, OutlineButton | Button |
| TextField, TextArea | TextField |
| Card, ElevatedCard, OutlinedCard | Card + shared CardSurface |
| Column, Row, Container, Scroll | Container |
| AlertDialog | AlertDialogHost (detached modal tree) |

## Example

Applications continue to use a single header:

```cpp
#include <compose/Compose.hpp>

using namespace simpleutils::gui::compose;

void ProjectCard(Composer& c) {
    auto show = c.remember<bool>("show", false);
    auto card = CardDefaults::elevated();

    card.cornerRadius = 20;
    c.Card(Modifier().fillMaxWidth().padding(20), card, [&] {
        c.Heading("Project overview", 2);
        c.Button("Review", [show] { show.set(true); });
    });

    if (show.get()) {
        AlertDialogOptions options;
        options.icon = AlertDialogIcon::Question;
        c.AlertDialog("Review project", "Continue?",
                      [show] { show.set(false); },
                      [show] { show.set(false); }, options);
    }
}
```

For focused maintenance, open `include/compose/components/Card.h` for its public
options and declarations, `src/components/Card.cpp` for node construction, and
`src/backends/wx/components/Card.cpp` / `CardSurface.cpp` for native visual
behavior. Other components follow the same layering.

## Adding a component

1. Define the public capability in `include/compose/components/MyComponent.h`.
2. Implement its node construction in `src/components/MyComponent.cpp`.
3. Include it from `Composer.h` and `Compose.hpp`, and add it as a Composer
   base capability (and friend when it needs access to private builder methods).
4. Add its node kind and payload to `Node.h` when needed.
5. Implement a private wxWidgets renderer/factory under
   `src/backends/wx/components/` and register it in `ElementFactory.cpp`.
6. Add headless node/state tests and native GUI tests.

## Validation

The included `tests/ComponentSeparationTests.cpp` exercises all 27 component
APIs, node construction, observable state, Card compatibility, AlertDialog
slots, dismissal callbacks, and dialog lifecycle at the composition level.

To run the new test directly from `uiutils2/` with the sibling backend present:

```bash
mkdir -p build
c++ -std=c++17 -Wall -Wextra -Wpedantic \
    -Iinclude -I../backendutils/include \
    src/core/*.cpp src/components/*.cpp src/Theme.cpp \
    tests/ComponentSeparationTests.cpp -o build/component-separation-tests
./build/component-separation-tests
```

All core and component translation units were compiled and linked with GNU
C++17 in a headless environment, and these regression tests passed. Public
headers were also checked as standalone includes. A temporary declaration-only
Message header was used for these headless checks because the full backend
repository was not available; the delivered sources use the actual backend
header and do not contain this stub.

wxWidgets and CMake were unavailable in the validation environment, so native
renderer compilation, rendering, mouse/keyboard events and Windows/macOS
builds still require validation in the real project.
