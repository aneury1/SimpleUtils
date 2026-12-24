# uiutils2 0.2.0 — Compose, OpenGL and example apps

C++17 declarative desktop components using wxWidgets 3.2. This package preserves
the source from the original uiutils2.zip and integrates the matching CMake
configuration with a new optional OpenGL component. No proprietary UI designs,
logos or music are included.

## Samples

| Target | Description |
| --- | --- |
| ShaderPlayground | Live native GLSL full-screen shader, editor, compile diagnostics, presets, mouse tracking, FPS control, context reset |
| ChatDesk | Original messaging UI, conversation list, local message sending, search, per-contact in-memory history |
| WaveRoom | Original desktop music UI, library search/filter, favorites, previous/next, repeat, real local playback of three original WAV clips via wxSound where available, OpenGL procedural artwork |
| ComposeCounter | Basic state/recomposition smoke test |
| WinampClone | Skinnable player, equalizer and playlist drawn on `Canvas`; Subsonic client (needs libcurl and OpenSSL) |
| WMP11 | Media Player 11 style UI with Subsonic playback and a scrollable playlist |

ChatDesk is a UI sample; no networking, authentication, persistence, encryption
or remote delivery is implemented. WaveRoom has copyrighted-service-independent
local playback only; no streaming service, login, pause/seek or DSP visualization.
The WAV clips are 10 seconds each, synthesized for this project. The progress bar is
a GUI timer approximation, not the audio device's sample clock. Favorites are in memory.

## Build

CMake 3.28+, C++17 compiler, wxWidgets 3.2 core/base. For OpenGL: wxWidgets GL
component, OpenGL driver with 3.3 core or newer, GLEW development package.

Example on Debian/Ubuntu (install CMake 3.28+ separately if distro is older):

```sh
sudo apt install build-essential cmake libwxgtk3.2-dev libgl-dev libglew-dev
cmake -S . -B build -DUIUTILS_ENABLE_OPENGL=ON \
  -DUIUTILS_BUILD_EXAMPLES=ON -DUIUTILS_BUILD_TESTS=ON \
  -DUIUTILS_FETCH_WXWIDGETS=OFF
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/bin/ShaderPlayground
./build/bin/ChatDesk
./build/bin/WaveRoom
```

On Windows use a wxWidgets build with GL, GLEW and a CMake toolchain (e.g.
vcpkg), and add the configuration subdirectory when running MSVC executables.
On macOS OpenGL is deprecated and limited to 4.1; request a supported core
profile. Native playback uses wxSound where the build supports it.
WaveRoom's WAV files are copied beside its binary at build/install time.

Without OpenGL, build using `-DUIUTILS_ENABLE_OPENGL=OFF` (default). The
OpenGLPanel API remains available and shows a useful fallback. No GLEW or
OpenGL development package is then required. The chat and music examples
do not require GPU rendering.

Audio through `MediaPlayer` uses wxMediaCtrl (`UIUTILS_ENABLE_MEDIA`, ON by
default): `sudo apt install libwxgtk-media3.2-dev`. The WinampClone example also
needs `libcurl4-openssl-dev libssl-dev`.

## Use from existing project

```cmake
set(UIUTILS_ENABLE_OPENGL ON CACHE BOOL "")
add_subdirectory(uiutils2)
target_link_libraries(myapp PRIVATE simpleutils::uiutils)
```

Both aliases `uiutils::uiutils` and `simpleutils::uiutils` are available.
Existing `simpleutils::simpleutils` (backendutils) is reused if available;
otherwise it is not required: the supplied Compose code did not call any
backendutils functions. Its unused Message.h include was removed. Applications
which previously relied on that transitive header should include it explicitly.
If your parent builds or finds wxWidgets first, enable its GL component when
UIUTILS_ENABLE_OPENGL is ON.

## Quick use

```cpp
#include <compose/Compose.hpp>
#include <compose/OpenGL.hpp>
using namespace simpleutils::gui::compose;
// Within a composable body:
OpenGLSpec gl;
gl.fragmentShader = defaultFragmentShader;
gl.targetFPS = 60;
gl.onError = [](const std::string& msg) { /* report errors */ };
composer.OpenGLPanel(gl, Modifier().key("scene").fillMaxWidth().height(400));
```

See [OpenGL documentation](docs/OpenGL.md) for mode selection, callbacks,
uniforms and resource ownership. See [validation](docs/VALIDATION.md) for test
results and remaining native verification.

See [Full-height layout correction](docs/LAYOUT_FIX.md) for desktop sizing behavior.
