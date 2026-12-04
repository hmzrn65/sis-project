#pragma once

#include <optional>
#include <string>

namespace sis {

enum class CommandType {
  Add,
  List,
  Get,
  Update,
  Delete,
  Init,
  Help,
  Version,
};

struct ParsedCommand {
  CommandType type{CommandType::Help};

  std::optional<long long> id;
  std::optional<std::string> name;
  std::optional<std::string> surname;
  std::optional<std::string> department;
  std::optional<std::string> email;

  std::optional<std::string> help_topic;
};

// Throws UsageError for malformed command lines. It does not touch the database.
ParsedCommand parse_command(int argc, char** argv);

void print_help(const std::string& topic = "");
void print_version();

}  // namespace sis
