#include "sis/database.hpp"

#include <pqxx/pqxx>

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "schema_sql.hpp"
#include "sis/errors.hpp"

namespace sis {
namespace {

Student row_to_student(const pqxx::row& row) {
  Student student;
  student.id = row["id"].as<long long>();
  student.name = row["name"].as<std::string>();
  student.surname = row["surname"].as<std::string>();
  student.department = row["department"].as<std::string>();
  student.email = row["email"].as<std::string>();
  return student;
}

std::vector<Student> rows_to_students(const pqxx::result& rows) {
  std::vector<Student> students;
  students.reserve(rows.size());
  for (const auto& row : rows) {
    students.push_back(row_to_student(row));
  }
  return students;
}

[[noreturn]] void throw_sql_error(const std::string& action,
                                  const pqxx::sql_error& error) {
  throw DatabaseError(action + ": " + error.what());
}

}  // namespace

Database::Database(const std::string& conninfo) {
  try {
    connection_ = std::make_unique<pqxx::connection>(conninfo);
    if (!connection_->is_open()) {
      throw DatabaseError("PostgreSQL connection is not open");
    }
  } catch (const SisError&) {
    throw;
  } catch (const std::exception& error) {
    throw DatabaseError(std::string("cannot connect to PostgreSQL: ") +
                        error.what());
  }
}

Database::~Database() = default;
Database::Database(Database&&) noexcept = default;
Database& Database::operator=(Database&&) noexcept = default;

void Database::ensure_schema() {
  try {
    pqxx::work transaction(*connection_);
    transaction.exec(sis::db::kSchemaSql);
    transaction.commit();
  } catch (const pqxx::sql_error& error) {
    throw_sql_error("schema initialization failed", error);
  } catch (const pqxx::failure& error) {
    throw DatabaseError(std::string("schema initialization failed: ") +
                        error.what());
  }
}

void Database::add(const Student& student) {
  try {
    pqxx::work transaction(*connection_);
    transaction.exec_params(
        "INSERT INTO students (id, name, surname, department, email) "
        "VALUES ($1, $2, $3, $4, $5)",
        student.id, student.name, student.surname, student.department,
        student.email);
    transaction.commit();
  } catch (const pqxx::unique_violation&) {
    throw ConflictError("student id or email already exists");
  } catch (const pqxx::sql_error& error) {
    throw_sql_error("insert failed", error);
  } catch (const pqxx::failure& error) {
    throw DatabaseError(std::string("insert failed: ") + error.what());
  }
}

std::optional<Student> Database::get(long long id) {
  try {
    pqxx::work transaction(*connection_);
    const pqxx::result rows = transaction.exec_params(
        "SELECT id, name, surname, department, email FROM students "
        "WHERE id = $1",
        id);
    transaction.commit();
    if (rows.empty()) {
      return std::nullopt;
    }
    return row_to_student(rows[0]);
  } catch (const pqxx::sql_error& error) {
    throw_sql_error("select failed", error);
  } catch (const pqxx::failure& error) {
    throw DatabaseError(std::string("select failed: ") + error.what());
  }
}

std::vector<Student> Database::list(
    const std::optional<std::string>& department) {
  try {
    pqxx::work transaction(*connection_);
    if (department.has_value()) {
      const pqxx::result rows = transaction.exec_params(
          "SELECT id, name, surname, department, email FROM students "
          "WHERE department = $1 ORDER BY id",
          *department);
      transaction.commit();
      return rows_to_students(rows);
    }

    const pqxx::result rows = transaction.exec(
        "SELECT id, name, surname, department, email FROM students "
        "ORDER BY id");
    transaction.commit();
    return rows_to_students(rows);
  } catch (const pqxx::sql_error& error) {
    throw_sql_error("list failed", error);
  } catch (const pqxx::failure& error) {
    throw DatabaseError(std::string("list failed: ") + error.what());
  }
}

bool Database::update(long long id,
                      const std::optional<std::string>& name,
                      const std::optional<std::string>& surname,
                      const std::optional<std::string>& department,
                      const std::optional<std::string>& email) {
  try {
    pqxx::work transaction(*connection_);
    const pqxx::result rows = transaction.exec_params(
        "UPDATE students SET "
        "name = COALESCE(NULLIF($2::varchar, ''), name), "
        "surname = COALESCE(NULLIF($3::varchar, ''), surname), "
        "department = COALESCE(NULLIF($4::varchar, ''), department), "
        "email = COALESCE(NULLIF($5::varchar, ''), email), "
        "updated_at = now() "
        "WHERE id = $1 RETURNING id",
        id, name.value_or(""), surname.value_or(""), department.value_or(""),
        email.value_or(""));
    transaction.commit();
    return !rows.empty();
  } catch (const pqxx::unique_violation&) {
    throw ConflictError("email already exists");
  } catch (const pqxx::sql_error& error) {
    throw_sql_error("update failed", error);
  } catch (const pqxx::failure& error) {
    throw DatabaseError(std::string("update failed: ") + error.what());
  }
}

bool Database::remove(long long id) {
  try {
    pqxx::work transaction(*connection_);
    const pqxx::result rows = transaction.exec_params(
        "DELETE FROM students WHERE id = $1 RETURNING id", id);
    transaction.commit();
    return !rows.empty();
  } catch (const pqxx::sql_error& error) {
    throw_sql_error("delete failed", error);
  } catch (const pqxx::failure& error) {
    throw DatabaseError(std::string("delete failed: ") + error.what());
  }
}

long long Database::count() {
  try {
    pqxx::work transaction(*connection_);
    const pqxx::result rows =
        transaction.exec("SELECT COUNT(*)::bigint AS count FROM students");
    transaction.commit();
    return rows[0]["count"].as<long long>();
  } catch (const pqxx::sql_error& error) {
    throw_sql_error("count failed", error);
  } catch (const pqxx::failure& error) {
    throw DatabaseError(std::string("count failed: ") + error.what());
  }
}

}  // namespace sis
