# ComposeCounter

A small standalone C++17 desktop application that consumes the installed
`uiutils` SDK via CMake. No wxWidgets code appears in the application and no
source checkout of uiutils is required.

## Requirements

- CMake 3.28+
- A C++17 compiler
- Installed uiutils 0.1 SDK with the theme headers
- The SDK's installed dependencies (SimpleUtils and wxWidgets as required by
  its exported package configuration)

The CMake target is `uiutils::uiutils`, provided by
`find_package(uiutils 0.1 CONFIG REQUIRED)`.

## Build and run

From this project directory, if uiutils is installed to a system prefix
such as /usr/local:

```sh
cmake -S . -B build
cmake --build build --parallel
./build/bin/ComposeCounter
```

If uiutils was installed under your home directory:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$HOME/.local"
cmake --build build --parallel
./build/bin/ComposeCounter
```

If the SDK and its dependencies are installed to separate prefixes, specify
both using a semicolon-separated list, for example:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="/opt/uiutils;/opt/simpleutils"
```

Alternatively, set `uiutils_DIR` to the actual directory containing
`uiutilsConfig.cmake`, not the include directory. On a typical Linux
installation this may be `/usr/local/lib/cmake/uiutils` or
`$HOME/.local/lib/cmake/uiutils` (the exact lib/lib64/multiarch directory may
differ). Use a fresh build directory or `cmake --fresh` after changing the
package location.

On Windows (multi-config generators such as Visual Studio):

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/sdk"
cmake --build build --config Release
.\build\bin\Release\ComposeCounter.exe
```

Shared-library installations may also require their runtime libraries to be
available through the OS loader's usual search paths.

## Tests

```sh
ctest --test-dir build --output-on-failure
```

The test exercises increment, decrement, reset, negative values, and
recomposition without opening a native window.
Set `-DBUILD_TESTING=OFF` for an application-only build.

## Structure

```text
ComposeCounter/
├── CMakeLists.txt
├── README.md
├── src/
│   ├── main.cpp
│   ├── CounterScreen.h
│   └── CounterScreen.cpp
└── tests/
    └── CounterTests.cpp
```

`main.cpp` configures the window and selects a theme. `CounterScreen.cpp`
contains the composable screen and remembered counter state.
To change its appearance, replace `themes::Arctic()` in main.cpp with
`themes::Midnight()`, `themes::Forest()`, or `Theme::bootstrap()`.

If CMake cannot resolve SimpleUtils or wxWidgets, first verify that the
dependencies required by your installed uiutils SDK are installed and that the
SDK's uiutilsConfig.cmake exposes them. The application does not fetch or build
a separate version of the library.
