#pragma once

#include <pqxx/connection>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sis/student.hpp"

namespace sis {

class Database {
 public:
  // An empty conninfo lets libpq read PGHOST/PGPORT/PGUSER/PGPASSWORD/PGDATABASE.
  explicit Database(const std::string& conninfo = "");
  ~Database();

  Database(const Database&) = delete;
  Database& operator=(const Database&) = delete;
  Database(Database&&) noexcept;
  Database& operator=(Database&&) noexcept;

  void ensure_schema();

  void add(const Student& student);
  std::optional<Student> get(long long id);
  std::vector<Student> list(
      const std::optional<std::string>& department = std::nullopt);
  bool update(long long id,
              const std::optional<std::string>& name,
              const std::optional<std::string>& surname,
              const std::optional<std::string>& department,
              const std::optional<std::string>& email);
  bool remove(long long id);
  long long count();

 private:
  std::unique_ptr<pqxx::connection> connection_;
};

}  // namespace sis
