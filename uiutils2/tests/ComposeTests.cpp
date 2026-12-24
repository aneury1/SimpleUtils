#include <compose/Compose.hpp>
#include <compose/OpenGL.hpp>
#include <iostream>
#include <stdexcept>
using namespace simpleutils::gui::compose;
void require(bool ok, const char* msg) {
  if (!ok)
    throw std::runtime_error(msg);
}
int main() {
  try {
    State<int> speed{1};
    Composition root([&](Composer& c) {
      OpenGLSpec s;
      s.targetFPS = 30;
      s.uniforms["speed"] = float(speed.get());
      c.OpenGLPanel(s, Modifier().key("gl").height(400));
      c.Text("Existing control");
    });
    root.render();
    const auto* gl = root.tree().find("gl");
    require(gl && gl->kind == NodeKind::OpenGL && gl->openGL, "OpenGL node");
    require(gl->modifier.heightPx == 400, "modifier");
    require(std::get<float>(gl->openGL->uniforms.at("speed")) == 1.f,
            "initial uniform");
    speed.set(2);
    require(root.dirty(), "state invalidation");
    root.render();
    require(std::get<float>(
                root.tree().find("gl")->openGL->uniforms.at("speed")) == 2.f,
            "updated uniform");
    bool rejected = false;
    try {
      Composition bad([](Composer& c) {
        OpenGLSpec s;
        s.targetFPS = 0;
        c.OpenGLPanel(s);
      });
      bad.render();
    } catch (const std::invalid_argument&) {
      rejected = true;
    }
    require(rejected, "invalid FPS rejected");
    rejected = false;
    try {
      Composition bad([](Composer& c) {
        OpenGLSpec s;
        s.majorVersion = 2;
        s.minorVersion = 1;
        c.OpenGLPanel(s);
      });
      bad.render();
    } catch (const std::invalid_argument&) {
      rejected = true;
    }
    require(rejected, "invalid GL version rejected");
    std::cout << "Compose OpenGL node tests passed\n";
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
