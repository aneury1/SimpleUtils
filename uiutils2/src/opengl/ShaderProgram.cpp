#include <compose/opengl/ShaderProgram.hpp>
#if UIUTILS_HAS_OPENGL
#include <GL/glew.h>
#include <algorithm>
#include <type_traits>
#include <utility>
namespace simpleutils::gui::compose {
namespace {
std::string logFor(GLuint id, bool program) {
  GLint n = 0;
  if (program)
    glGetProgramiv(id, GL_INFO_LOG_LENGTH, &n);
  else
    glGetShaderiv(id, GL_INFO_LOG_LENGTH, &n);
  std::string s(static_cast<size_t>(std::max(n, 1)), '\0');
  GLsizei written = 0;
  if (program)
    glGetProgramInfoLog(id, n, &written, s.data());
  else
    glGetShaderInfoLog(id, n, &written, s.data());
  s.resize(static_cast<size_t>(std::max(written, 0)));
  return s;
}
GLuint stage(GLenum type, const std::string& source, std::string& error) {
  GLuint shader = glCreateShader(type);
  if (!shader) {
    error = "glCreateShader failed";
    return 0;
  }
  const char* ptr = source.c_str();
  glShaderSource(shader, 1, &ptr, nullptr);
  glCompileShader(shader);
  GLint ok = 0;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    error = (type == GL_VERTEX_SHADER ? "Vertex: " : "Fragment: ") +
            logFor(shader, false);
    glDeleteShader(shader);
    return 0;
  }
  return shader;
}
}  // namespace
ShaderProgram::~ShaderProgram() {
  reset();
}
ShaderProgram::ShaderProgram(ShaderProgram&& o) noexcept
    : program_(std::exchange(o.program_, 0)),
      locations_(std::move(o.locations_)) {}
ShaderProgram& ShaderProgram::operator=(ShaderProgram&& o) noexcept {
  if (this != &o) {
    reset();
    program_ = std::exchange(o.program_, 0);
    locations_ = std::move(o.locations_);
  }
  return *this;
}
void ShaderProgram::reset() noexcept {
  if (program_)
    glDeleteProgram(program_);
  abandon();
}
void ShaderProgram::abandon() noexcept {
  program_ = 0;
  locations_.clear();
}
bool ShaderProgram::compile(const std::string& v, const std::string& f,
                            std::string& error) {
  error.clear();
  GLuint vs = stage(GL_VERTEX_SHADER, v, error);
  if (!vs)
    return false;
  GLuint fs = stage(GL_FRAGMENT_SHADER, f, error);
  if (!fs) {
    glDeleteShader(vs);
    return false;
  }
  GLuint p = glCreateProgram();
  if (!p) {
    glDeleteShader(vs);
    glDeleteShader(fs);
    error = "glCreateProgram failed";
    return false;
  }
  glAttachShader(p, vs);
  glAttachShader(p, fs);
  glLinkProgram(p);
  glDetachShader(p, vs);
  glDetachShader(p, fs);
  glDeleteShader(vs);
  glDeleteShader(fs);
  GLint ok = 0;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    error = "Link: " + logFor(p, true);
    glDeleteProgram(p);
    return false;
  }
  reset();
  program_ = p;
  return true;
}
void ShaderProgram::bind() const {
  glUseProgram(program_);
}
void ShaderProgram::unbind() {
  glUseProgram(0);
}
void ShaderProgram::setUniform(const std::string& name,
                               const GLUniform& value) {
  if (!program_)
    return;
  auto it = locations_.find(name);
  if (it == locations_.end())
    it = locations_.emplace(name, glGetUniformLocation(program_, name.c_str()))
             .first;
  const GLint loc = it->second;
  if (loc < 0)
    return;
  std::visit(
      [&](const auto& v) {
        using T = std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T, int>)
          glUniform1i(loc, v);
        else if constexpr (std::is_same_v<T, float>)
          glUniform1f(loc, v);
        else if constexpr (std::is_same_v<T, std::array<float, 2>>)
          glUniform2fv(loc, 1, v.data());
        else if constexpr (std::is_same_v<T, std::array<float, 3>>)
          glUniform3fv(loc, 1, v.data());
        else if constexpr (std::is_same_v<T, std::array<float, 4>>)
          glUniform4fv(loc, 1, v.data());
        else
          glUniformMatrix4fv(loc, 1, GL_FALSE, v.data());
      },
      value);
}
}  // namespace simpleutils::gui::compose
#endif
