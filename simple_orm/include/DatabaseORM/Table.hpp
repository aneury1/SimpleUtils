#pragma once

#include <cctype>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "Database/DatabaseFramework.hpp"
#include "DatabaseORM/Field.hpp"

template <typename Entity, typename KeyType>
class Table {
 public:
  explicit Table(std::string tableName) : name(std::move(tableName)) {}
  Table(const Table&) = delete;
  Table& operator=(const Table&) = delete;
  Table(Table&&) = delete;
  Table& operator=(Table&&) = delete;

  static bool CreateTable(std::string& error) {
    Entity entity;
    if (!entity.ValidateIdentifiers(error) || entity.fields.empty()) {
      if (error.empty())
        error = OrmStrings::Get("error.no_fields");
      return false;
    }

    std::ostringstream sql;
    sql << "CREATE TABLE IF NOT EXISTS " << Quote(entity.name) << '(';
    for (std::size_t index = 0; index < entity.fields.size(); ++index) {
      if (index != 0)
        sql << ',';
      IField* field = entity.fields[index];
      sql << Quote(field->Name()) << ' ' << field->SqlType();
      const Constraint constraints = field->Constraints();
      if (HasConstraint(constraints, Constraint::PrimaryKey))
        sql << " PRIMARY KEY";
      if (HasConstraint(constraints, Constraint::AutoIncrement))
        sql << " AUTOINCREMENT";
      if (HasConstraint(constraints, Constraint::NotNull))
        sql << " NOT NULL";
      if (HasConstraint(constraints, Constraint::Unique))
        sql << " UNIQUE";
    }
    sql << ')';
    return DatabaseFramework::Instance().ExecuteScript(sql.str(), error);
  }

  bool Insert(std::string& error) {
    if (!Validate(error) || !ValidateIdentifiers(error))
      return false;

    std::vector<IField*> insertFields;
    for (IField* field : fields) {
      if (!HasConstraint(field->Constraints(), Constraint::AutoIncrement) ||
          field->HasValue())
        insertFields.push_back(field);
    }
    if (insertFields.empty()) {
      error = OrmStrings::Get("error.no_fields");
      return false;
    }

    std::ostringstream sql;
    sql << "INSERT INTO " << Quote(name) << '(';
    DatabaseParameters parameters;
    for (std::size_t index = 0; index < insertFields.size(); ++index) {
      if (index != 0)
        sql << ',';
      sql << Quote(insertFields[index]->Name());
      parameters.push_back(insertFields[index]->ToDatabaseValue());
    }
    sql << ") VALUES(";
    for (std::size_t index = 0; index < insertFields.size(); ++index)
      sql << (index == 0 ? "?" : ",?");
    sql << ')';

    DatabaseFramework& database = DatabaseFramework::Instance();
    if (!database.Execute(sql.str(), parameters, error))
      return false;
    IField* primaryKey = PrimaryKey();
    if (primaryKey &&
        HasConstraint(primaryKey->Constraints(), Constraint::AutoIncrement) &&
        !primaryKey->HasValue())
      return primaryKey->FromDatabaseText(
          std::to_string(database.LastInsertId()), error);
    return true;
  }

  bool Update(std::string& error) {
    if (!Validate(error) || !ValidateIdentifiers(error))
      return false;
    IField* primaryKey = PrimaryKey();
    if (!primaryKey) {
      error = OrmStrings::Get("error.primary_key_missing");
      return false;
    }
    if (!primaryKey->HasValue()) {
      error = OrmStrings::Get("error.primary_key_value");
      return false;
    }

    std::ostringstream sql;
    sql << "UPDATE " << Quote(name) << " SET ";
    DatabaseParameters parameters;
    bool first = true;
    for (IField* field : fields) {
      if (field == primaryKey)
        continue;
      sql << (first ? "" : ",") << Quote(field->Name()) << "=?";
      first = false;
      parameters.push_back(field->ToDatabaseValue());
    }
    if (first) {
      error = OrmStrings::Get("error.no_fields");
      return false;
    }
    sql << " WHERE " << Quote(primaryKey->Name()) << "=?";
    parameters.push_back(primaryKey->ToDatabaseValue());
    return DatabaseFramework::Instance().Execute(sql.str(), parameters, error);
  }

  bool Delete(std::string& error) {
    IField* primaryKey = PrimaryKey();
    if (!primaryKey) {
      error = OrmStrings::Get("error.primary_key_missing");
      return false;
    }
    if (!primaryKey->HasValue()) {
      error = OrmStrings::Get("error.primary_key_value");
      return false;
    }
    const std::string sql = "DELETE FROM " + Quote(name) + " WHERE " +
                            Quote(primaryKey->Name()) + "=?";
    return DatabaseFramework::Instance().Execute(
        sql, {primaryKey->ToDatabaseValue()}, error);
  }

  static std::unique_ptr<Entity> FindById(const KeyType& id,
                                          std::string& error) {
    Entity schema;
    IField* primaryKey = schema.PrimaryKey();
    if (!primaryKey) {
      error = OrmStrings::Get("error.primary_key_missing");
      return nullptr;
    }
    const std::string sql = "SELECT * FROM " + Quote(schema.name) + " WHERE " +
                            Quote(primaryKey->Name()) + "=? LIMIT 1";
    const DatabaseRows rows = DatabaseFramework::Instance().Query(
        sql, {FieldTypeTraits<KeyType>::ToValue(id)}, error);
    if (!error.empty())
      return nullptr;
    if (rows.empty()) {
      error = OrmStrings::Get("error.record_missing");
      return nullptr;
    }
    auto entity = std::make_unique<Entity>();
    return entity->Load(rows.front(), error) ? std::move(entity) : nullptr;
  }

  static std::vector<std::unique_ptr<Entity>> All(std::string& error) {
    return Where("", {}, error);
  }

  static std::vector<std::unique_ptr<Entity>> Where(
      const std::string& condition, const DatabaseParameters& parameters,
      std::string& error) {
    Entity schema;
    std::string sql = "SELECT * FROM " + Quote(schema.name);
    if (!condition.empty())
      sql += " WHERE " + condition;
    const DatabaseRows rows =
        DatabaseFramework::Instance().Query(sql, parameters, error);
    std::vector<std::unique_ptr<Entity>> entities;
    if (!error.empty())
      return entities;
    for (const DatabaseRow& row : rows) {
      auto entity = std::make_unique<Entity>();
      if (!entity->Load(row, error)) {
        entities.clear();
        return entities;
      }
      entities.push_back(std::move(entity));
    }
    return entities;
  }

  bool Validate(std::string& error) const {
    error.clear();
    for (const IField* field : fields)
      if (!field->Validate(error))
        return false;
    return true;
  }

 protected:
  template <typename... FieldTypes>
  void Register(FieldTypes&... registeredFields) {
    (fields.push_back(&registeredFields), ...);
  }

 private:
  static bool IsIdentifier(const std::string& identifier) {
    if (identifier.empty())
      return false;
    for (const unsigned char character : identifier)
      if (!std::isalnum(character) && character != '_')
        return false;
    return true;
  }

  static std::string Quote(const std::string& identifier) {
    return '"' + identifier + '"';
  }

  bool ValidateIdentifiers(std::string& error) const {
    if (!IsIdentifier(name)) {
      error = OrmStrings::Get("error.identifier");
      return false;
    }
    for (const IField* field : fields) {
      if (!IsIdentifier(field->Name())) {
        error = OrmStrings::Get("error.identifier");
        return false;
      }
    }
    return true;
  }

  IField* PrimaryKey() {
    for (IField* field : fields)
      if (HasConstraint(field->Constraints(), Constraint::PrimaryKey))
        return field;
    return nullptr;
  }

  bool Load(const DatabaseRow& row, std::string& error) {
    for (IField* field : fields) {
      const auto found = row.find(field->Name());
      if (found != row.end() && !field->FromDatabaseText(found->second, error))
        return false;
    }
    return true;
  }

  std::string name;
  std::vector<IField*> fields;
};
