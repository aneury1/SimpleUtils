#pragma once

#include "Database/DatabaseFramework.hpp"
#include "DatabaseORM/OrmStrings.h"

#include <cctype>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

template <typename T>
struct OpaqueValueConverter;

template <>
struct OpaqueValueConverter<std::string> {
  static std::string Convert(const std::string& value) { return value; }
};

template <>
struct OpaqueValueConverter<int> {
  static int Convert(const std::string& value) { return std::stoi(value); }
};

template <>
struct OpaqueValueConverter<std::int64_t> {
  static std::int64_t Convert(const std::string& value) {
    return std::stoll(value);
  }
};

template <>
struct OpaqueValueConverter<double> {
  static double Convert(const std::string& value) { return std::stod(value); }
};

template <>
struct OpaqueValueConverter<float> {
  static float Convert(const std::string& value) { return std::stof(value); }
};

template <>
struct OpaqueValueConverter<bool> {
  static bool Convert(const std::string& value) {
    return std::stoi(value) != 0;
  }
};

class OpaqueRow {
 public:
  OpaqueRow() = default;
  explicit OpaqueRow(DatabaseRow values) : values(std::move(values)) {}

  bool Contains(const std::string& column) const {
    return values.find(column) != values.end();
  }

  const std::string& operator[](const std::string& column) const {
    const auto found = values.find(column);
    if (found == values.end())
      throw std::out_of_range(OrmStrings::Get("error.column_missing") + " " +
                              column);
    return found->second;
  }

  template <typename T>
  T Get(const std::string& column) const {
    return OpaqueValueConverter<T>::Convert((*this)[column]);
  }

  template <typename T>
  bool TryGet(const std::string& column, T& result, std::string& error) const {
    try {
      result = Get<T>(column);
      return true;
    } catch (const std::out_of_range&) {
      error = OrmStrings::Get("error.column_missing") + " " + column;
      return false;
    } catch (const std::exception&) {
      error = OrmStrings::Get("error.value_conversion") + " " + column;
      return false;
    }
  }

  const DatabaseRow& Columns() const { return values; }

 private:
  DatabaseRow values;
};

using OpaqueRows = std::vector<OpaqueRow>;
using OpaqueValues = std::map<std::string, DatabaseValue>;

class OpaqueTable {
 public:
  explicit OpaqueTable(std::string tableName) : name(std::move(tableName)) {}

  OpaqueRows Select(const std::vector<std::string>& columns,
                    const std::string& condition,
                    const DatabaseParameters& parameters, std::string& error,
                    const std::vector<std::string>& orderBy = {},
                    std::size_t limit = 0) const {
    OpaqueRows result;
    if (!ValidateIdentifier(name, error))
      return result;
    std::string sql = "SELECT ";
    if (columns.empty())
      sql += '*';
    else {
      for (std::size_t index = 0; index < columns.size(); ++index) {
        if (!ValidateIdentifier(columns[index], error))
          return result;
        sql += (index == 0 ? "" : ",") + Quote(columns[index]);
      }
    }
    sql += " FROM " + Quote(name);
    if (!condition.empty())
      sql += " WHERE " + condition;
    if (!orderBy.empty()) {
      sql += " ORDER BY ";
      for (std::size_t index = 0; index < orderBy.size(); ++index) {
        if (!ValidateIdentifier(orderBy[index], error))
          return result;
        sql += (index == 0 ? "" : ",") + Quote(orderBy[index]);
      }
    }
    if (limit != 0)
      sql += " LIMIT " + std::to_string(limit);

    DatabaseRows rows =
        DatabaseFramework::Instance().Query(sql, parameters, error);
    for (DatabaseRow& row : rows)
      result.emplace_back(std::move(row));
    return result;
  }

  OpaqueRows All(std::string& error) const { return Select({}, "", {}, error); }

  bool Insert(const OpaqueValues& values, std::string& error) const {
    if (!ValidateValues(values, error))
      return false;
    std::string sql = "INSERT INTO " + Quote(name) + '(';
    std::string placeholders;
    DatabaseParameters parameters;
    for (const auto& [column, value] : values) {
      sql += (parameters.empty() ? "" : ",") + Quote(column);
      placeholders += (parameters.empty() ? "?" : ",?");
      parameters.push_back(value);
    }
    sql += ") VALUES(" + placeholders + ')';
    return DatabaseFramework::Instance().Execute(sql, parameters, error);
  }

  bool Update(const OpaqueValues& values, const std::string& condition,
              const DatabaseParameters& conditionParameters,
              std::string& error) const {
    if (condition.empty()) {
      error = OrmStrings::Get("error.condition_required");
      return false;
    }
    if (!ValidateValues(values, error))
      return false;
    std::string sql = "UPDATE " + Quote(name) + " SET ";
    DatabaseParameters parameters;
    for (const auto& [column, value] : values) {
      sql += (parameters.empty() ? "" : ",") + Quote(column) + "=?";
      parameters.push_back(value);
    }
    sql += " WHERE " + condition;
    parameters.insert(parameters.end(), conditionParameters.begin(),
                      conditionParameters.end());
    return DatabaseFramework::Instance().Execute(sql, parameters, error);
  }

  bool Delete(const std::string& condition,
              const DatabaseParameters& parameters, std::string& error) const {
    if (condition.empty()) {
      error = OrmStrings::Get("error.condition_required");
      return false;
    }
    if (!ValidateIdentifier(name, error))
      return false;
    std::string sql = "DELETE FROM " + Quote(name);
    sql += " WHERE " + condition;
    return DatabaseFramework::Instance().Execute(sql, parameters, error);
  }

 private:
  static std::string Quote(const std::string& identifier) {
    return '"' + identifier + '"';
  }

  static bool ValidateIdentifier(const std::string& identifier,
                                 std::string& error) {
    if (identifier.empty()) {
      error = OrmStrings::Get("error.identifier");
      return false;
    }
    for (const unsigned char character : identifier) {
      if (!std::isalnum(character) && character != '_') {
        error = OrmStrings::Get("error.identifier");
        return false;
      }
    }
    return true;
  }

  bool ValidateValues(const OpaqueValues& values, std::string& error) const {
    if (!ValidateIdentifier(name, error))
      return false;
    if (values.empty()) {
      error = OrmStrings::Get("error.no_fields");
      return false;
    }
    for (const auto& [column, value] : values) {
      (void)value;
      if (!ValidateIdentifier(column, error))
        return false;
    }
    return true;
  }

  std::string name;
};
