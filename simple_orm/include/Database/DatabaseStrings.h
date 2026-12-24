#pragma once

#include <map>
#include <string>

namespace DatabaseStrings {
inline const std::map<std::string, std::string> Text = {
    {"error.open", "No se pudo abrir la base de datos."},
    {"error.not_initialized",
     "La base de datos central no está inicializada."}};

inline const std::string& Get(const std::string& identifier) {
  const auto found = Text.find(identifier);
  static const std::string Missing = "[Texto no definido]";
  return found == Text.end() ? Missing : found->second;
}
}  // namespace DatabaseStrings
