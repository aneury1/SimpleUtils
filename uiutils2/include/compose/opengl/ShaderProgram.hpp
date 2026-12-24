#pragma once
#include <compose/OpenGL.hpp>
#include <cstdint>
#include <unordered_map>

namespace simpleutils::gui::compose {
#if UIUTILS_HAS_OPENGL
/// Move-only program. All operations (including destructor/reset) require
/// the owning OpenGL context (or a compatible shared context) to be current.
class ST_COMPOSE_API ShaderProgram {
 public:
  ShaderProgram() = default;
  ~ShaderProgram();
  ShaderProgram(const ShaderProgram&) = delete;
  ShaderProgram& operator=(const ShaderProgram&) = delete;
  ShaderProgram(ShaderProgram&& other) noexcept;
  ShaderProgram& operator=(ShaderProgram&& other) noexcept;
  // Strong guarantee: compile/link failure preserves previous program.
  bool compile(const std::string& vertex, const std::string& fragment,
               std::string& error);
  void bind() const;
  static void unbind();
  void setUniform(const std::string& name, const GLUniform& value);
  void reset() noexcept;
  // Only for context-loss teardown: the native context owns reclamation.
  void abandon() noexcept;
  std::uint32_t id() const noexcept { return program_; }

 private:
  std::uint32_t program_ = 0;
  std::unordered_map<std::string, int> locations_;
};
#endif
}  // namespace simpleutils::gui::compose
