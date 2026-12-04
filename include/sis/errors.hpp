#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace sis {

// Base class for all expected application errors. The exit code is used by
// main() so that shell scripts and CI can distinguish failure categories.
class SisError : public std::runtime_error {
 public:
  SisError(std::string message, int exit_code)
      : std::runtime_error(std::move(message)), exit_code_(exit_code) {}

  [[nodiscard]] int exit_code() const noexcept { return exit_code_; }

 private:
  int exit_code_;
};

class UsageError : public SisError {
 public:
  explicit UsageError(const std::string& message) : SisError(message, 2) {}
};

class ValidationError : public SisError {
 public:
  explicit ValidationError(const std::string& message) : SisError(message, 2) {}
};

class NotFoundError : public SisError {
 public:
  explicit NotFoundError(const std::string& message) : SisError(message, 3) {}
};

class DatabaseError : public SisError {
 public:
  explicit DatabaseError(const std::string& message) : SisError(message, 4) {}
};

class ConflictError : public SisError {
 public:
  explicit ConflictError(const std::string& message) : SisError(message, 5) {}
};

}  // namespace sis
