#pragma once
#include <array>
#include <compose/Export.hpp>
#include <functional>
#include <map>
#include <string>
#include <variant>

#ifndef UIUTILS_HAS_OPENGL
#define UIUTILS_HAS_OPENGL 0
#endif

namespace simpleutils::gui::compose {

struct OpenGLFrame {
  int width = 0, height = 0;  // framebuffer pixels
  double time = 0, deltaTime = 0;
  float mouseX = 0, mouseY = 0;  // framebuffer pixels, origin bottom left
};

using GLUniform =
    std::variant<int, float, std::array<float, 2>, std::array<float, 3>,
                 std::array<float, 4>, std::array<float, 16>>;

struct OpenGLSpec {
  std::string vertexShader;    // empty selects built-in full-screen triangle
  std::string fragmentShader;  // empty selects built-in animation
  int targetFPS = 60;
  bool continuousRendering = true;
  int majorVersion = 3, minorVersion = 3;
  std::map<std::string, GLUniform> uniforms;
  // A changed revision recreates the native surface/context, e.g. to reset resources.
  unsigned contextRevision = 0;
  // Initialize/render/resize/destroy run on GUI thread with a current context.
  // Input/error callbacks run on the GUI thread; no current context is promised.
  // onRender replaces the automatic full-screen pass if set.
  std::function<void()> onInitialize;
  std::function<void(const OpenGLFrame&)> onRender;
  std::function<void(int, int)> onResize;
  std::function<void()> onDestroy;
  std::function<void(const std::string&)> onError;
  std::function<void(float, float, int, bool)> onMouseButton;
  std::function<void(int, bool)> onKey;
};

inline constexpr bool openGLCompiled = UIUTILS_HAS_OPENGL != 0;
inline constexpr const char* defaultVertexShader = R"GLSL(#version 330 core
void main() {
    vec2 p[3] = vec2[](vec2(-1,-1), vec2(3,-1), vec2(-1,3));
    gl_Position = vec4(p[gl_VertexID],0,1);
}
)GLSL";
inline constexpr const char* defaultFragmentShader = R"GLSL(#version 330 core
uniform float uTime;
uniform vec2 uResolution;
uniform vec2 uMouse;
out vec4 fragColor;
void main(){
    vec2 p = (2.0*gl_FragCoord.xy-uResolution)/max(uResolution.y,1.0);
    float r = length(p);
    vec3 col = .5+.5*cos(uTime+6.0*r+vec3(0,2,4));
    fragColor = vec4(col*(.8+.2*cos(12.0*p.x+uTime)),1);
}
)GLSL";
}  // namespace simpleutils::gui::compose
