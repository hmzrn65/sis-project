#include "test_framework.hpp"

#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <optional>
#include <string>

#include "sis/database.hpp"
#include "sis/errors.hpp"

namespace {

constexpr long long kBaseId = 900000;

sis::Student make_student(long long id, const std::string& name,
                          const std::string& surname,
                          const std::string& department,
                          const std::string& email) {
  return sis::Student{id, name, surname, department, email};
}

void cleanup(std::initializer_list<long long> ids) {
  try {
    sis::Database database;
    for (const long long id : ids) {
      database.remove(id);
    }
  } catch (...) {
    // Cleanup is best-effort; the actual test will report a meaningful error.
  }
}

}  // namespace

TEST(schema_initialization_is_idempotent) {
  sis::Database database;
  database.ensure_schema();
  database.ensure_schema();
  CHECK(database.count() >= 0);
}

TEST(add_and_get_student) {
  cleanup({kBaseId + 1});
  sis::Database database;
  database.ensure_schema();

  const sis::Student student =
      make_student(kBaseId + 1, "Test", "User", "CSE", "test.user@school.edu");
  database.add(student);

  const std::optional<sis::Student> fetched = database.get(student.id);
  CHECK(fetched.has_value());
  CHECK_EQ(fetched->id, student.id);
  CHECK_EQ(fetched->name, std::string("Test"));
  CHECK_EQ(fetched->surname, std::string("User"));
  CHECK_EQ(fetched->department, std::string("CSE"));
  CHECK_EQ(fetched->email, std::string("test.user@school.edu"));

  cleanup({student.id});
}

TEST(list_returns_inserted_students) {
  cleanup({kBaseId + 2, kBaseId + 3});
  sis::Database database;
  database.ensure_schema();

  database.add(make_student(kBaseId + 2, "Ali", "Yilmaz", "CSE",
                            "ali.yilmaz@school.edu"));
  database.add(make_student(kBaseId + 3, "Ayse", "Demir", "EEE",
                            "ayse.demir@school.edu"));

  const auto students = database.list();
  bool found_ali = false;
  bool found_ayse = false;
  for (const auto& student : students) {
    if (student.id == kBaseId + 2) {
      found_ali = true;
    }
    if (student.id == kBaseId + 3) {
      found_ayse = true;
    }
  }
  CHECK(found_ali);
  CHECK(found_ayse);

  cleanup({kBaseId + 2, kBaseId + 3});
}

TEST(list_filters_by_department) {
  cleanup({kBaseId + 4, kBaseId + 5});
  sis::Database database;
  database.ensure_schema();

  database.add(make_student(kBaseId + 4, "Cse", "Student", "CSE",
                            "cse.student@school.edu"));
  database.add(make_student(kBaseId + 5, "Eee", "Student", "EEE",
                            "eee.student@school.edu"));

  const auto students = database.list(std::string("CSE"));
  bool found_cse = false;
  for (const auto& student : students) {
    CHECK_EQ(student.department, std::string("CSE"));
    if (student.id == kBaseId + 4) {
      found_cse = true;
    }
  }
  CHECK(found_cse);

  cleanup({kBaseId + 4, kBaseId + 5});
}

TEST(update_changes_fields_and_keeps_others) {
  cleanup({kBaseId + 6});
  sis::Database database;
  database.ensure_schema();

  database.add(make_student(kBaseId + 6, "Old", "Name", "CSE",
                            "old.name@school.edu"));
  const bool updated =
      database.update(kBaseId + 6, std::string("New"), std::nullopt,
                      std::string("AI"), std::nullopt);
  CHECK(updated);

  const auto fetched = database.get(kBaseId + 6);
  CHECK(fetched.has_value());
  CHECK_EQ(fetched->name, std::string("New"));
  CHECK_EQ(fetched->surname, std::string("Name"));
  CHECK_EQ(fetched->department, std::string("AI"));
  CHECK_EQ(fetched->email, std::string("old.name@school.edu"));

  cleanup({kBaseId + 6});
}

TEST(update_missing_student_returns_false) {
  sis::Database database;
  database.ensure_schema();
  CHECK(!database.update(kBaseId + 90, std::string("Nobody"), std::nullopt,
                         std::nullopt, std::nullopt));
}

TEST(delete_removes_student) {
  cleanup({kBaseId + 7});
  sis::Database database;
  database.ensure_schema();

  database.add(make_student(kBaseId + 7, "Delete", "Me", "CSE",
                            "delete.me@school.edu"));
  CHECK(database.remove(kBaseId + 7));
  CHECK(!database.get(kBaseId + 7).has_value());
}

TEST(delete_missing_student_returns_false) {
  sis::Database database;
  database.ensure_schema();
  CHECK(!database.remove(kBaseId + 91));
}

TEST(duplicate_id_is_rejected) {
  cleanup({kBaseId + 8});
  sis::Database database;
  database.ensure_schema();

  database.add(make_student(kBaseId + 8, "First", "Student", "CSE",
                            "first.student@school.edu"));
  const sis::Student duplicate = make_student(
      kBaseId + 8, "Second", "Student", "CSE", "second.student@school.edu");
  CHECK_THROWS_AS(database.add(duplicate), sis::ConflictError);

  cleanup({kBaseId + 8});
}

TEST(duplicate_email_is_rejected) {
  cleanup({kBaseId + 9, kBaseId + 10});
  sis::Database database;
  database.ensure_schema();

  database.add(make_student(kBaseId + 9, "First", "Student", "CSE",
                            "same.email@school.edu"));
  const sis::Student duplicate = make_student(
      kBaseId + 10, "Second", "Student", "CSE", "same.email@school.edu");
  CHECK_THROWS_AS(database.add(duplicate), sis::ConflictError);

  cleanup({kBaseId + 9, kBaseId + 10});
}

TEST(failed_insert_rolls_back) {
  cleanup({kBaseId + 11, kBaseId + 12});
  sis::Database database;
  database.ensure_schema();

  database.add(make_student(kBaseId + 11, "First", "Student", "CSE",
                            "rollback@school.edu"));
  const long long before = database.count();

  const sis::Student duplicate = make_student(
      kBaseId + 12, "Second", "Student", "CSE", "rollback@school.edu");
  CHECK_THROWS_AS(database.add(duplicate), sis::ConflictError);
  CHECK_EQ(database.count(), before);

  cleanup({kBaseId + 11, kBaseId + 12});
}

int main() {
  if (std::getenv("SIS_INTEGRATION") == nullptr) {
    std::cout << "[  SKIP  ] Integration tests need SIS_INTEGRATION=1 and "
                 "PGHOST/PGUSER/PGPASSWORD/PGDATABASE.\n";
    return 0;
  }
  return sis::test::run_all();
}
