# ComposeCounter

Copy this folder anywhere. It needs CMake 3.28+, a C++17 compiler and an
installed simpleutilsGUICompose SDK. The static SDK also needs the wxWidgets
development files. See [ComposeCounter.cpp](ComposeCounter.cpp) for the UI
and [Strings.hpp](Strings.hpp) for its labels.

From this folder on Linux:

```sh
cmake -S . -B build
cmake --build build
./build/ComposeCounter
```

CMake searches standard system locations and `~/.local` on Unix. For a
custom SDK location, add `-DCMAKE_PREFIX_PATH=/path/to/sdk` to the first
command. The SDK provides `simpleutils::GUICompose` and locates Core for you.
