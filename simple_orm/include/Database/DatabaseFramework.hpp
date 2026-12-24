#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <variant>
#include <vector>

#if defined(_WIN32)
#if defined(VAOFFICE_DATABASE_BUILD)
#define VAOFFICE_DATABASE_API __declspec(dllexport)
#else
#define VAOFFICE_DATABASE_API __declspec(dllimport)
#endif
#else
#define VAOFFICE_DATABASE_API __attribute__((visibility("default")))
#endif

using DatabaseValue =
    std::variant<std::nullptr_t, std::int64_t, double, std::string>;
using DatabaseParameters = std::vector<DatabaseValue>;
using DatabaseRow = std::map<std::string, std::string>;
using DatabaseRows = std::vector<DatabaseRow>;

class VAOFFICE_DATABASE_API DatabaseFramework {
 public:
  static DatabaseFramework& Instance();

  bool Initialize(const std::string& databasePath, std::string& error);
  bool IsInitialized() const;
  const std::string& GetDatabasePath() const;

  bool Execute(const std::string& sql, const DatabaseParameters& parameters,
               std::string& error);
  DatabaseRows Query(const std::string& sql,
                     const DatabaseParameters& parameters, std::string& error);
  bool ExecuteScript(const std::string& sql, std::string& error);

  bool Begin(std::string& error);
  bool Commit(std::string& error);
  bool Rollback(std::string& error);
  std::int64_t LastInsertId() const;
  int ChangedRows() const;

  DatabaseFramework(const DatabaseFramework&) = delete;
  DatabaseFramework& operator=(const DatabaseFramework&) = delete;

 private:
  DatabaseFramework() = default;
  ~DatabaseFramework();
  bool Bind(void* statement, const DatabaseParameters& parameters,
            std::string& error);

  void* connection = nullptr;
  std::string databasePath;
  mutable std::recursive_mutex mutex;
};
