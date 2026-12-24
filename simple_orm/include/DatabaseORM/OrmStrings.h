#pragma once

#include <map>
#include <string>

namespace OrmStrings {
inline const std::map<std::string, std::string> Text = {
    {"error.field_required", "El campo obligatorio no tiene valor."},
    {"error.field_invalid", "El valor del campo no es válido."},
    {"error.primary_key_missing",
     "La tabla no tiene una clave primaria configurada."},
    {"error.primary_key_value", "La clave primaria no tiene valor."},
    {"error.record_missing", "El registro solicitado no existe."},
    {"error.identifier", "El identificador de tabla o columna no es válido."},
    {"error.no_fields",
     "No existen campos disponibles para ejecutar la operación."},
    {"error.column_missing", "La fila no contiene la columna solicitada."},
    {"error.value_conversion",
     "No fue posible convertir el valor de la columna."},
    {"error.condition_required",
     "La operación requiere una condición para evitar cambios masivos."}};

inline const std::string& Get(const std::string& identifier) {
  const auto found = Text.find(identifier);
  static const std::string Missing = "[Texto no definido]";
  return found == Text.end() ? Missing : found->second;
}
}  // namespace OrmStrings
