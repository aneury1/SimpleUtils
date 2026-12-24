#pragma once

#include "Database/DatabaseFramework.hpp"
#include "DatabaseORM/Constraint.hpp"
#include "DatabaseORM/OrmStrings.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

class IField {
 public:
  virtual ~IField() = default;
  virtual const std::string& Name() const = 0;
  virtual const char* SqlType() const = 0;
  virtual Constraint Constraints() const = 0;
  virtual bool HasValue() const = 0;
  virtual DatabaseValue ToDatabaseValue() const = 0;
  virtual bool FromDatabaseText(const std::string& text,
                                std::string& error) = 0;
  virtual bool Validate(std::string& error) const = 0;
};

template <typename T>
struct FieldTypeTraits;

template <>
struct FieldTypeTraits<int> {
  static constexpr const char* SqlType = "INTEGER";
  static DatabaseValue ToValue(int value) {
    return static_cast<std::int64_t>(value);
  }
  static int FromText(const std::string& text) { return std::stoi(text); }
};

template <>
struct FieldTypeTraits<std::int64_t> {
  static constexpr const char* SqlType = "INTEGER";
  static DatabaseValue ToValue(std::int64_t value) { return value; }
  static std::int64_t FromText(const std::string& text) {
    return std::stoll(text);
  }
};

template <>
struct FieldTypeTraits<bool> {
  static constexpr const char* SqlType = "INTEGER";
  static DatabaseValue ToValue(bool value) {
    return std::int64_t{value ? 1 : 0};
  }
  static bool FromText(const std::string& text) { return std::stoi(text) != 0; }
};

template <>
struct FieldTypeTraits<float> {
  static constexpr const char* SqlType = "REAL";
  static DatabaseValue ToValue(float value) {
    return static_cast<double>(value);
  }
  static float FromText(const std::string& text) { return std::stof(text); }
};

template <>
struct FieldTypeTraits<double> {
  static constexpr const char* SqlType = "REAL";
  static DatabaseValue ToValue(double value) { return value; }
  static double FromText(const std::string& text) { return std::stod(text); }
};

template <>
struct FieldTypeTraits<std::string> {
  static constexpr const char* SqlType = "TEXT";
  static DatabaseValue ToValue(const std::string& value) { return value; }
  static std::string FromText(const std::string& text) { return text; }
};

template <typename T>
class Field : public IField {
 public:
  using Validator = std::function<bool(const T&)>;

  explicit Field(std::string columnName) : name(std::move(columnName)) {}

  Field& SetConstraints(Constraint value) {
    constraints = value;
    return *this;
  }

  Field& SetValidator(Validator validator, std::string message) {
    validators.push_back({std::move(validator), std::move(message)});
    return *this;
  }

  Field& operator=(const T& newValue) {
    value = newValue;
    return *this;
  }

  const T& Value() const { return value.value(); }
  T ValueOr(const T& fallback) const { return value.value_or(fallback); }
  operator const T&() const { return Value(); }
  void Clear() { value.reset(); }

  const std::string& Name() const override { return name; }
  const char* SqlType() const override { return FieldTypeTraits<T>::SqlType; }
  Constraint Constraints() const override { return constraints; }
  bool HasValue() const override { return value.has_value(); }

  DatabaseValue ToDatabaseValue() const override {
    return value ? FieldTypeTraits<T>::ToValue(*value) : DatabaseValue{nullptr};
  }

  bool FromDatabaseText(const std::string& text, std::string& error) override {
    try {
      value = FieldTypeTraits<T>::FromText(text);
      return true;
    } catch (const std::exception& exception) {
      error = exception.what();
      return false;
    }
  }

  bool Validate(std::string& error) const override {
    if (!value) {
      if (HasConstraint(constraints, Constraint::NotNull) &&
          !HasConstraint(constraints, Constraint::AutoIncrement)) {
        error = OrmStrings::Get("error.field_required") + " " + name;
        return false;
      }
      return true;
    }
    for (const ValidationRule& rule : validators) {
      if (!rule.validator(*value)) {
        error = rule.message.empty() ? OrmStrings::Get("error.field_invalid")
                                     : rule.message;
        return false;
      }
    }
    return true;
  }

 private:
  struct ValidationRule {
    Validator validator;
    std::string message;
  };

  std::string name;
  std::optional<T> value;
  Constraint constraints = Constraint::None;
  std::vector<ValidationRule> validators;
};
