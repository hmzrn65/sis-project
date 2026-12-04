#pragma once

#include <fstream>
#include <string>

namespace sis {

enum class LogLevel { Debug = 0, Info = 1, Warn = 2, Error = 3 };

class Logger {
 public:
  explicit Logger(LogLevel level = LogLevel::Info,
                  const std::string& file_path = "");

  void debug(const std::string& message);
  void info(const std::string& message);
  void warn(const std::string& message);
  void error(const std::string& message);

  static LogLevel parse_level(const std::string& value);

 private:
  void log(LogLevel level, const std::string& message);

  LogLevel level_;
  std::ofstream file_;
};

}  // namespace sis
