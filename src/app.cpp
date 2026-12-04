#include "sis/app.hpp"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "sis/cli.hpp"
#include "sis/database.hpp"
#include "sis/errors.hpp"
#include "sis/validation.hpp"

namespace sis {
namespace {

std::string clip(const std::string& value, std::size_t width) {
  if (value.size() <= width) {
    return value;
  }
  if (width <= 3) {
    return value.substr(0, width);
  }
  return value.substr(0, width - 3) + "...";
}

void print_students(const std::vector<Student>& students) {
  if (students.empty()) {
    std::cout << "No students found.\n";
    return;
  }

  std::cout << std::left << std::setw(8) << "ID" << std::setw(18) << "NAME"
            << std::setw(18) << "SURNAME" << std::setw(14) << "DEPARTMENT"
            << "EMAIL\n";
  std::cout << std::string(88, '-') << '\n';
  for (const auto& student : students) {
    std::cout << std::left << std::setw(8) << student.id << std::setw(18)
              << clip(student.name, 17) << std::setw(18)
              << clip(student.surname, 17) << std::setw(14)
              << clip(student.department, 13) << clip(student.email, 40)
              << '\n';
  }
}

void print_student(const Student& student) {
  std::cout << "ID:         " << student.id << '\n'
            << "Name:       " << student.name << '\n'
            << "Surname:    " << student.surname << '\n'
            << "Department: " << student.department << '\n'
            << "Email:      " << student.email << '\n';
}

void handle_add(Database& database, const ParsedCommand& command,
                Logger& logger) {
  const long long id = command.id.value();
  validation::validate_id(id);

  Student student;
  student.id = id;
  student.name = validation::validate_name(command.name.value(), "name");
  student.surname =
      validation::validate_name(command.surname.value(), "surname");
  student.department =
      validation::validate_department(command.department.value());
  student.email = validation::normalize_email(command.email.value());
  validation::validate_email(student.email);

  database.add(student);
  std::cout << "Student added: " << student.id << '\n';
  logger.info("student added id=" + std::to_string(student.id));
}

void handle_list(Database& database, const ParsedCommand& command,
                 Logger& logger) {
  std::optional<std::string> department;
  if (command.department.has_value()) {
    department = validation::validate_department(*command.department);
  }

  const std::vector<Student> students = database.list(department);
  print_students(students);
  logger.info("students listed count=" + std::to_string(students.size()));
}

void handle_get(Database& database, const ParsedCommand& command,
                Logger& logger) {
  const long long id = command.id.value();
  validation::validate_id(id);

  const std::optional<Student> student = database.get(id);
  if (!student.has_value()) {
    throw NotFoundError("student not found: " + std::to_string(id));
  }
  print_student(*student);
  logger.info("student fetched id=" + std::to_string(id));
}

void handle_update(Database& database, const ParsedCommand& command,
                   Logger& logger) {
  const long long id = command.id.value();
  validation::validate_id(id);

  std::optional<std::string> name;
  std::optional<std::string> surname;
  std::optional<std::string> department;
  std::optional<std::string> email;

  if (command.name.has_value()) {
    name = validation::validate_name(*command.name, "name");
  }
  if (command.surname.has_value()) {
    surname = validation::validate_name(*command.surname, "surname");
  }
  if (command.department.has_value()) {
    department = validation::validate_department(*command.department);
  }
  if (command.email.has_value()) {
    email = validation::normalize_email(*command.email);
    validation::validate_email(*email);
  }

  if (!database.update(id, name, surname, department, email)) {
    throw NotFoundError("student not found: " + std::to_string(id));
  }
  std::cout << "Student updated: " << id << '\n';
  logger.info("student updated id=" + std::to_string(id));
}

void handle_delete(Database& database, const ParsedCommand& command,
                   Logger& logger) {
  const long long id = command.id.value();
  validation::validate_id(id);

  if (!database.remove(id)) {
    throw NotFoundError("student not found: " + std::to_string(id));
  }
  std::cout << "Student deleted: " << id << '\n';
  logger.info("student deleted id=" + std::to_string(id));
}

}  // namespace

App::App(Logger& logger) : logger_(logger) {}

int App::run(int argc, char** argv) {
  try {
    const ParsedCommand command = parse_command(argc, argv);

    if (command.type == CommandType::Help) {
      print_help(command.help_topic.value_or(""));
      return 0;
    }
    if (command.type == CommandType::Version) {
      print_version();
      return 0;
    }

    Database database;
    database.ensure_schema();

    switch (command.type) {
      case CommandType::Add:
        handle_add(database, command, logger_);
        break;
      case CommandType::List:
        handle_list(database, command, logger_);
        break;
      case CommandType::Get:
        handle_get(database, command, logger_);
        break;
      case CommandType::Update:
        handle_update(database, command, logger_);
        break;
      case CommandType::Delete:
        handle_delete(database, command, logger_);
        break;
      case CommandType::Init:
        std::cout << "Database schema ready.\n";
        logger_.info("database schema ready");
        break;
      case CommandType::Help:
      case CommandType::Version:
        break;
    }
    return 0;
  } catch (const SisError& error) {
    logger_.error(error.what());
    std::cerr << "error: " << error.what() << '\n';
    return error.exit_code();
  } catch (const std::exception& error) {
    logger_.error(std::string("unexpected error: ") + error.what());
    std::cerr << "error: " << error.what() << '\n';
    return 1;
  }
}

}  // namespace sis
