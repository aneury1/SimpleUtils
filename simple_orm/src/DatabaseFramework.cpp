#include "Database/DatabaseFramework.hpp"
#include "Database/DatabaseStrings.h"

#include <sqlite3.h>

#include <utility>

DatabaseFramework& DatabaseFramework::Instance() {
  static DatabaseFramework instance;
  return instance;
}

DatabaseFramework::~DatabaseFramework() {
  std::lock_guard<std::recursive_mutex> lock(mutex);
  if (connection)
    sqlite3_close(static_cast<sqlite3*>(connection));
}

bool DatabaseFramework::Initialize(const std::string& path,
                                   std::string& error) {
  std::lock_guard<std::recursive_mutex> lock(mutex);
  error.clear();
  if (connection && databasePath == path)
    return true;
  if (connection) {
    sqlite3_close(static_cast<sqlite3*>(connection));
    connection = nullptr;
  }
  sqlite3* database = nullptr;
  if (sqlite3_open(path.c_str(), &database) != SQLITE_OK) {
    error = database ? sqlite3_errmsg(database)
                     : DatabaseStrings::Get("error.open");
    if (database)
      sqlite3_close(database);
    return false;
  }
  sqlite3_busy_timeout(database, 5000);
  sqlite3_exec(database, "PRAGMA foreign_keys=ON", nullptr, nullptr, nullptr);
  sqlite3_exec(database, "PRAGMA journal_mode=WAL", nullptr, nullptr, nullptr);
  connection = database;
  databasePath = path;
  return true;
}

bool DatabaseFramework::IsInitialized() const {
  std::lock_guard<std::recursive_mutex> lock(mutex);
  return connection != nullptr;
}

const std::string& DatabaseFramework::GetDatabasePath() const {
  return databasePath;
}

bool DatabaseFramework::Bind(void* rawStatement,
                             const DatabaseParameters& parameters,
                             std::string& error) {
  sqlite3_stmt* statement = static_cast<sqlite3_stmt*>(rawStatement);
  for (std::size_t index = 0; index < parameters.size(); ++index) {
    const int position = static_cast<int>(index + 1);
    const DatabaseValue& value = parameters[index];
    int result = SQLITE_ERROR;
    if (std::holds_alternative<std::nullptr_t>(value))
      result = sqlite3_bind_null(statement, position);
    else if (std::holds_alternative<std::int64_t>(value))
      result = sqlite3_bind_int64(statement, position,
                                  std::get<std::int64_t>(value));
    else if (std::holds_alternative<double>(value))
      result =
          sqlite3_bind_double(statement, position, std::get<double>(value));
    else {
      const std::string& text = std::get<std::string>(value);
      result = sqlite3_bind_text(statement, position, text.c_str(), -1,
                                 SQLITE_TRANSIENT);
    }
    if (result != SQLITE_OK) {
      error = sqlite3_errmsg(static_cast<sqlite3*>(connection));
      return false;
    }
  }
  return true;
}

bool DatabaseFramework::Execute(const std::string& sql,
                                const DatabaseParameters& parameters,
                                std::string& error) {
  std::lock_guard<std::recursive_mutex> lock(mutex);
  error.clear();
  if (!connection) {
    error = DatabaseStrings::Get("error.not_initialized");
    return false;
  }
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2(static_cast<sqlite3*>(connection), sql.c_str(), -1,
                         &statement, nullptr) != SQLITE_OK) {
    error = sqlite3_errmsg(static_cast<sqlite3*>(connection));
    return false;
  }
  if (!Bind(statement, parameters, error)) {
    sqlite3_finalize(statement);
    return false;
  }
  const bool success = sqlite3_step(statement) == SQLITE_DONE;
  if (!success)
    error = sqlite3_errmsg(static_cast<sqlite3*>(connection));
  sqlite3_finalize(statement);
  return success;
}

DatabaseRows DatabaseFramework::Query(const std::string& sql,
                                      const DatabaseParameters& parameters,
                                      std::string& error) {
  std::lock_guard<std::recursive_mutex> lock(mutex);
  error.clear();
  DatabaseRows rows;
  if (!connection) {
    error = DatabaseStrings::Get("error.not_initialized");
    return rows;
  }
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2(static_cast<sqlite3*>(connection), sql.c_str(), -1,
                         &statement, nullptr) != SQLITE_OK) {
    error = sqlite3_errmsg(static_cast<sqlite3*>(connection));
    return rows;
  }
  if (!Bind(statement, parameters, error)) {
    sqlite3_finalize(statement);
    return rows;
  }
  int result = SQLITE_ROW;
  while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
    DatabaseRow row;
    for (int column = 0; column < sqlite3_column_count(statement); ++column) {
      const char* name = sqlite3_column_name(statement, column);
      const unsigned char* value = sqlite3_column_text(statement, column);
      row[name ? name : ""] = value ? reinterpret_cast<const char*>(value) : "";
    }
    rows.push_back(std::move(row));
  }
  if (result != SQLITE_DONE)
    error = sqlite3_errmsg(static_cast<sqlite3*>(connection));
  sqlite3_finalize(statement);
  return rows;
}

bool DatabaseFramework::ExecuteScript(const std::string& sql,
                                      std::string& error) {
  std::lock_guard<std::recursive_mutex> lock(mutex);
  error.clear();
  if (!connection) {
    error = DatabaseStrings::Get("error.not_initialized");
    return false;
  }
  char* message = nullptr;
  const int result = sqlite3_exec(static_cast<sqlite3*>(connection),
                                  sql.c_str(), nullptr, nullptr, &message);
  if (result != SQLITE_OK) {
    error =
        message ? message : sqlite3_errmsg(static_cast<sqlite3*>(connection));
    sqlite3_free(message);
    return false;
  }
  return true;
}

bool DatabaseFramework::Begin(std::string& error) {
  return Execute("BEGIN IMMEDIATE", {}, error);
}
bool DatabaseFramework::Commit(std::string& error) {
  return Execute("COMMIT", {}, error);
}
bool DatabaseFramework::Rollback(std::string& error) {
  return Execute("ROLLBACK", {}, error);
}
std::int64_t DatabaseFramework::LastInsertId() const {
  std::lock_guard<std::recursive_mutex> lock(mutex);
  return connection
             ? sqlite3_last_insert_rowid(static_cast<sqlite3*>(connection))
             : 0;
}

int DatabaseFramework::ChangedRows() const {
  std::lock_guard<std::recursive_mutex> lock(mutex);
  return connection ? sqlite3_changes(static_cast<sqlite3*>(connection)) : 0;
}
