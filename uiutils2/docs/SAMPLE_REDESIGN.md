# Sample redesign

ChatDesk follows the WhatsApp Web light desktop layout: navigation rail, searchable chat list, avatar initials, selected conversation, green outgoing and white incoming bubbles, and a bottom composer. All and Groups filters, thread selection and local sending remain functional. This is a local demo, not a WhatsApp client; check marks are illustrative, not network delivery receipts.

WaveRoom follows Spotify's desktop dark palette (#000000, #121212, #242424, #1ed760), with library navigation, global search, quick-play tiles, collection cards, track list, now-playing panel and bottom transport. Artwork is procedural or symbolic, not Spotify assets. Playback is local WAV playback; stop is not pause, and there is no streaming or Spotify integration.

The WAV filename conversion handles C++17 and C++20 UTF-8 paths. The OpenGL loader accepts the Linux no-GLX-display status only when a current GL context and required core function pointers are present; this is a guarded compatibility workaround, not a replacement EGL loader.

Build using `cmake -S . -B build -DUIUTILS_BUILD_EXAMPLES=ON -DUIUTILS_ENABLE_OPENGL=ON` and `cmake --build build -j`. OpenGL can be disabled for a static cover. Runtime and visual verification require a desktop with wxWidgets and appropriate graphics/audio drivers.
