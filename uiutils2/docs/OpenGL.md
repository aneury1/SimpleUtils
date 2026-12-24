# OpenGLPanel
The component is a new leaf NodeKind::OpenGL. The normal reconciler retains
the native wrapper when its node key and kind match. wxGLCanvas provides
the rendering target, wxGLContext supplies a private context, wxTimer schedules
paint events independent of declarative recomposition, and ShaderProgram owns
a linked program and caches uniform locations.

- Shader mode: supply a fragment shader and optionally a vertex shader. By
  default a full-screen triangle is drawn with an empty VAO.
- Custom mode: provide onRender to take full responsibility for drawing.
  Use onInitialize to allocate buffers, textures, shaders, etc.; use onDestroy
  to release them. The context is current for these callbacks when available.
  onResize gets framebuffer pixels, not logical UI coordinates.
- Set `contextRevision` to a new value when context-owned resources or callback
  lifecycle identity change. Changing major/minor version or revision also
  recreates the native surface; ordinary uniform, FPS and shader updates do not.
- Invalid GLSL is reported once per changed source and keeps the previous
  linked program if one exists. Successful compilation after an error sends an
  empty error string. Native initialization failures stop the rendering loop;
  change contextRevision to retry.
- A hidden panel skips paint and refresh work. A non-continuous panel redraws
  for resize, mouse movement, and recomposition. uTime is elapsed wall-clock
  time since initialization; it is not a simulation clock that freezes on pause.
- No background thread owns a context. State callbacks are scheduled via the
  existing Compose GUI thread. Do not retain native context externally.
- A driver can reject the requested OpenGL version or pixel format. No fallback
  to fixed-function rendering is attempted. If teardown cannot activate a
  context, its destruction reclaims GPU objects; the user onDestroy hook cannot
  safely execute GL calls in that case.

## Standard uniforms
| Uniform | Type | Meaning |
| --- | --- | --- |
| uTime | float | elapsed seconds |
| uDeltaTime | float | seconds since previous paint |
| uResolution | vec2 | framebuffer dimensions |
| uMouse | vec2 | framebuffer pointer, bottom-left origin |

User uniforms support int, float, vec2, vec3, vec4, mat4 (column major).
Uniforms with inactive locations are ignored by GL; names matching standard
uniforms override them because user uniforms are applied last.

```cpp
gl.uniforms["uSpeed"] = 1.5f;
gl.uniforms["uTint"] = std::array<float,3>{1.f,.4f,.3f};
```

## Custom renderer
When GL is enabled, include <GL/glew.h> before any native GL headers.
The `compose/opengl/ShaderProgram.hpp` class offers move-only program ownership,
compile/link diagnostics, bind/unbind and typed uniform updates. All operations
including destruction require its owning current context; destroy from
onDestroy or use abandon() only when the GL context is irrecoverably lost.
For custom rendering, bind your own program, VAO and textures and issue draw
calls in onRender. Texture, framebuffer and geometry management are intentionally
left to the renderer rather than expanding the public API with untested wrappers.

Input callbacks onMouseButton (x, y, native button enum, pressed) and onKey
(native key code, pressed) are GUI events and do not guarantee a current GL
context. Store input state and consume it in onRender.
