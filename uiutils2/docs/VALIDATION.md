# Validation
- Passed: native-independent Compose tree unit tests built with Debian g++ 14.2
  and -std=c++17 -Wall -Wextra -pedantic. Tests cover node construction,
  modifier propagation, state invalidation, uniform updates and invalid version/FPS.
- Passed: C++17 syntax checks of ShaderPlayground, ChatDesk, ComposeCounter.
- Native build and runtime were not verified in the authoring environment:
  wxWidgets/GLEW runtime libraries are present but their headers, wx-config and
  CMake executable are not. WaveRoom uses the native wxSound API and could not
  be syntax-checked here. No claims are made about the appearance on native GUI
  platforms or GPU/audio driver compatibility.
- Manual verification after native build: launch all targets; compile valid and
  invalid shaders; verify last good shader is preserved, FPS/resize, mouse and
  context reset; verify sending and switching conversations; check WAV playback,
  next/previous, repeat and search. Test with GPU support on and off.
