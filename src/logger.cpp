#include "sis/logger.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "sis/errors.hpp"

namespace sis {
namespace {

const char* level_name(LogLevel level) {
  switch (level) {
    case LogLevel::Debug:
      return "DEBUG";
    case LogLevel::Info:
      return "INFO";
    case LogLevel::Warn:
      return "WARN";
    case LogLevel::Error:
      return "ERROR";
  }
  return "UNKNOWN";
}

std::string timestamp_utc() {
  const auto now = std::chrono::system_clock::now();
  const std::time_t time = std::chrono::system_clock::to_time_t(now);
  const std::tm* utc = std::gmtime(&time);
  if (utc == nullptr) {
    return "1970-01-01T00:00:00Z";
  }
  std::ostringstream stream;
  stream << std::put_time(utc, "%Y-%m-%dT%H:%M:%SZ");
  return stream.str();
}

}  // namespace

Logger::Logger(LogLevel level, const std::string& file_path) : level_(level) {
  if (!file_path.empty()) {
    file_.open(file_path, std::ios::app);
    if (!file_.is_open()) {
      throw std::runtime_error("cannot open log file: " + file_path);
    }
  }
}

LogLevel Logger::parse_level(const std::string& value) {
  std::string upper = value;
  std::transform(upper.begin(), upper.end(), upper.begin(),
                 [](unsigned char character) {
                   return static_cast<char>(std::toupper(character));
                 });
  if (upper == "DEBUG") {
    return LogLevel::Debug;
  }
  if (upper == "INFO") {
    return LogLevel::Info;
  }
  if (upper == "WARN" || upper == "WARNING") {
    return LogLevel::Warn;
  }
  if (upper == "ERROR") {
    return LogLevel::Error;
  }
  throw ValidationError(
      "invalid SIS_LOG_LEVEL: " + value + " (use DEBUG, INFO, WARN or ERROR)");
}

void Logger::debug(const std::string& message) { log(LogLevel::Debug, message); }
void Logger::info(const std::string& message) { log(LogLevel::Info, message); }
void Logger::warn(const std::string& message) { log(LogLevel::Warn, message); }
void Logger::error(const std::string& message) { log(LogLevel::Error, message); }

void Logger::log(LogLevel level, const std::string& message) {
  if (static_cast<int>(level) < static_cast<int>(level_)) {
    return;
  }
  const std::string line =
      timestamp_utc() + " [" + level_name(level) + "] " + message;
  std::cerr << line << '\n';
  if (file_.is_open()) {
    file_ << line << '\n';
    file_.flush();
  }
}

}  // namespace sis
