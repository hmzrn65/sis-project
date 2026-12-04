#include "sis/cli.hpp"

#include <iostream>
#include <string>

#include "sis/errors.hpp"

#ifndef SIS_VERSION
#define SIS_VERSION "dev"
#endif

namespace sis {
namespace {

bool is_option(const std::string& argument, const std::string& name) {
  return argument == name || argument.rfind(name + "=", 0) == 0;
}

std::string option_value(int& index, int argc, char** argv,
                         const std::string& argument,
                         const std::string& name) {
  const std::string prefix = name + "=";
  if (argument.rfind(prefix, 0) == 0) {
    return argument.substr(prefix.size());
  }
  if (index + 1 >= argc) {
    throw UsageError("missing value for " + name);
  }
  const std::string value = argv[index + 1];
  if (value.rfind("--", 0) == 0) {
    throw UsageError("missing value for " + name);
  }
  ++index;
  return value;
}

long long parse_id(const std::string& value) {
  std::size_t consumed = 0;
  long long id = 0;
  try {
    id = std::stoll(value, &consumed);
  } catch (const std::exception&) {
    throw UsageError("--id must be an integer: " + value);
  }
  if (consumed != value.size()) {
    throw UsageError("--id must be an integer: " + value);
  }
  if (id <= 0) {
    throw UsageError("--id must be a positive integer: " + value);
  }
  return id;
}

void require(bool condition, const std::string& message) {
  if (!condition) {
    throw UsageError(message);
  }
}

}  // namespace

ParsedCommand parse_command(int argc, char** argv) {
  ParsedCommand parsed;
  if (argc < 2) {
    parsed.type = CommandType::Help;
    return parsed;
  }

  const std::string name = argv[1];
  if (name == "--help" || name == "-h") {
    parsed.type = CommandType::Help;
    return parsed;
  }
  if (name == "--version" || name == "-V") {
    parsed.type = CommandType::Version;
    return parsed;
  }

  if (name == "add") {
    parsed.type = CommandType::Add;
  } else if (name == "list") {
    parsed.type = CommandType::List;
  } else if (name == "get") {
    parsed.type = CommandType::Get;
  } else if (name == "update") {
    parsed.type = CommandType::Update;
  } else if (name == "delete") {
    parsed.type = CommandType::Delete;
  } else if (name == "init") {
    parsed.type = CommandType::Init;
  } else if (name == "help") {
    parsed.type = CommandType::Help;
    if (argc > 3) {
      throw UsageError("help accepts at most one topic");
    }
    if (argc == 3) {
      parsed.help_topic = argv[2];
    }
    return parsed;
  } else {
    throw UsageError("unknown command: " + name +
                     "\nRun 'sis help' for usage.");
  }

  if (argc >= 3 &&
      (std::string(argv[2]) == "--help" || std::string(argv[2]) == "-h")) {
    parsed.type = CommandType::Help;
    parsed.help_topic = name;
    return parsed;
  }

  for (int index = 2; index < argc; ++index) {
    const std::string argument = argv[index];

    if (parsed.type == CommandType::Add ||
        parsed.type == CommandType::Update) {
      if (is_option(argument, "--id")) {
        parsed.id = parse_id(option_value(index, argc, argv, argument, "--id"));
      } else if (is_option(argument, "--name")) {
        parsed.name = option_value(index, argc, argv, argument, "--name");
      } else if (is_option(argument, "--surname")) {
        parsed.surname =
            option_value(index, argc, argv, argument, "--surname");
      } else if (is_option(argument, "--dept")) {
        parsed.department =
            option_value(index, argc, argv, argument, "--dept");
      } else if (is_option(argument, "--email")) {
        parsed.email = option_value(index, argc, argv, argument, "--email");
      } else {
        throw UsageError("unknown option for " + name + ": " + argument);
      }
    } else if (parsed.type == CommandType::List) {
      if (is_option(argument, "--dept")) {
        parsed.department =
            option_value(index, argc, argv, argument, "--dept");
      } else {
        throw UsageError("unknown option for list: " + argument);
      }
    } else if (parsed.type == CommandType::Get ||
               parsed.type == CommandType::Delete) {
      if (is_option(argument, "--id")) {
        parsed.id = parse_id(option_value(index, argc, argv, argument, "--id"));
      } else {
        throw UsageError("unknown option for " + name + ": " + argument);
      }
    } else {
      throw UsageError("init does not accept options: " + argument);
    }
  }

  switch (parsed.type) {
    case CommandType::Add:
      require(parsed.id.has_value() && parsed.name.has_value() &&
                  parsed.surname.has_value() &&
                  parsed.department.has_value() && parsed.email.has_value(),
              "add requires --id, --name, --surname, --dept and --email");
      break;
    case CommandType::Update:
      require(parsed.id.has_value(), "update requires --id");
      require(parsed.name.has_value() || parsed.surname.has_value() ||
                  parsed.department.has_value() || parsed.email.has_value(),
              "update requires at least one of --name, --surname, --dept or "
              "--email");
      break;
    case CommandType::Get:
    case CommandType::Delete:
      require(parsed.id.has_value(), name + " requires --id");
      break;
    case CommandType::List:
    case CommandType::Init:
    case CommandType::Help:
    case CommandType::Version:
      break;
  }

  return parsed;
}

void print_help(const std::string& topic) {
  if (topic == "add") {
    std::cout << "Usage: sis add --id ID --name NAME --surname SURNAME "
                 "--dept DEPARTMENT --email EMAIL\n";
    return;
  }
  if (topic == "list") {
    std::cout << "Usage: sis list [--dept DEPARTMENT]\n";
    return;
  }
  if (topic == "get") {
    std::cout << "Usage: sis get --id ID\n";
    return;
  }
  if (topic == "update") {
    std::cout << "Usage: sis update --id ID [--name NAME] [--surname SURNAME] "
                 "[--dept DEPARTMENT] [--email EMAIL]\n";
    return;
  }
  if (topic == "delete") {
    std::cout << "Usage: sis delete --id ID\n";
    return;
  }
  if (topic == "init") {
    std::cout << "Usage: sis init\n";
    return;
  }
  if (topic == "help") {
    std::cout << "Usage: sis help [command]\n";
    return;
  }
  if (!topic.empty()) {
    std::cout << "Unknown help topic: " << topic << "\n\n";
  }

  std::cout
      << "Student Information System (SIS) " << SIS_VERSION << "\n\n"
      << "Usage:\n"
      << "  sis <command> [options]\n\n"
      << "Commands:\n"
      << "  add      Add a student\n"
      << "  list     List students (optionally filter by department)\n"
      << "  get      Show one student\n"
      << "  update   Update student fields\n"
      << "  delete   Delete a student\n"
      << "  init     Create or verify the database schema\n"
      << "  help     Show this help or command help\n"
      << "  --version  Show the application version\n\n"
      << "Examples:\n"
      << "  sis add --id 1001 --name Ali --surname Yilmaz --dept CSE "
         "--email ali@school.edu\n"
      << "  sis list --dept CSE\n"
      << "  sis update --id 1001 --email ali.yilmaz@school.edu\n"
      << "  sis delete --id 1001\n"
      << "  sis help add\n";
}

void print_version() { std::cout << "sis " << SIS_VERSION << '\n'; }

}  // namespace sis
