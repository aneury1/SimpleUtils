#include <compose/Compose.hpp>
#include <compose/OpenGL.hpp>
#include <compose/Platform.hpp>
using namespace simpleutils::gui::compose;
namespace {
const std::string waves = R"GLSL(#version 330 core
uniform vec2 uResolution;
uniform float uTime;
uniform float uSpeed;
out vec4 color;
void main(){
    vec2 p=gl_FragCoord.xy/max(uResolution,vec2(1));
    float a=sin(12.0*p.x+uTime*uSpeed+3.0*cos(7.0*p.y));
    color=vec4(mix(vec3(.08,.15,.38),vec3(.35,.85,.77),.5+.5*a),1);
}
)GLSL";
const std::string grid = R"GLSL(#version 330 core
uniform vec2 uResolution;
uniform vec2 uMouse;
uniform float uTime;
out vec4 color;
void main(){
    vec2 p=(gl_FragCoord.xy-uMouse)/max(uResolution.y,1.);
    float d=length(p);
    float v=.5+.5*sin(45.0*d-uTime*3.0);
    color=vec4(vec3(.16,.35,.85)*v+vec3(.06,.04,.12),1);
}
)GLSL";
}  // namespace
int main(int argc, char** argv) {
  WindowOptions o;
  o.title = "Shader Playground";
  o.width = 1180;
  o.height = 760;
  o.minWidth = 900;
  o.minHeight = 600;
  o.scrollRoot = false;
  return run(
      o,
      [](Composer& c) {
        auto source = c.remember<std::string>("source", waves);
        auto active = c.remember<std::string>("active", waves);
        auto error = c.remember<std::string>("error", "");
        auto fps = c.remember<int>("fps", 60);
        auto playing = c.remember<bool>("playing", true);
        auto speed = c.remember<int>("speed", 100);
        auto revision = c.remember<unsigned>("revision", 0);
        c.Column(Modifier().fill().padding(20).gap(12), [&] {
          c.Heading("Shader Playground", 1);
          c.Text("GLSL 330 | edit, compile and preview a native OpenGL surface",
                 TextStyle::Muted);
          c.Row(Modifier().fillMaxWidth().gap(8), [&] {
            c.Button("Waves", [source, active] {
              source.set(waves);
              active.set(waves);
            });
            c.OutlineButton("Mouse ripples", [source, active] {
              source.set(grid);
              active.set(grid);
            });
            c.OutlineButton("Compile",
                            [source, active] { active.set(source.value()); });
            c.OutlineButton("Reset context",
                            [revision] { revision.set(revision.value() + 1); });
            c.Checkbox("Animate", playing.get(),
                       [playing](bool v) { playing.set(v); });
          });
          c.Row(Modifier().fillMaxWidth().gap(12), [&] {
            c.Text("FPS");
            c.IntegerField(
                fps.get(), 1, 120, [fps](int v) { fps.set(v); },
                Modifier().width(90));
            c.Text("Speed %");
            c.IntegerField(
                speed.get(), 0, 300, [speed](int v) { speed.set(v); },
                Modifier().width(100), 10);
          });
          c.Row(Modifier().fillMaxWidth().weight(1).gap(12), [&] {
            c.Column(Modifier().weight(1).fillMaxHeight().gap(8), [&] {
              c.Heading("Fragment shader", 3);
              c.TextArea(
                  source.get(),
                  [source](const std::string& v) { source.set(v); }, "GLSL",
                  Modifier().fillMaxWidth().minHeight(280).weight(1).key(
                      "editor"));
            });
            c.Column(Modifier().weight(1).fillMaxHeight().gap(8), [&] {
              c.Heading("Live preview", 3);
              OpenGLSpec gl;
              gl.fragmentShader = active.get();
              gl.targetFPS = fps.get();
              gl.continuousRendering = playing.get();
              gl.contextRevision = revision.get();
              gl.uniforms["uSpeed"] = speed.get() / 100.f;
              gl.onError = [error](const std::string& msg) {
                error.set(msg);
              };
              c.OpenGLPanel(
                  gl, Modifier().fillMaxWidth().minHeight(280).weight(1).key(
                          "preview"));
            });
          });
          if (!openGLCompiled)
            c.Alert("Rebuild with UIUTILS_ENABLE_OPENGL=ON.", Variant::Warning);
          else if (!error.get().empty())
            c.TextArea(error.get(), {}, "",
                       Modifier().fillMaxWidth().height(100).readonly());
          else
            c.Text(
                "Edit the shader and press Compile. Invalid shaders preserve "
                "the last working program.",
                TextStyle::Small);
        });
      },
      argc, argv);
}
