#pragma once

#include "sis/logger.hpp"

namespace sis {

class App {
 public:
  explicit App(Logger& logger);

  // Returns a process exit code. Expected errors are logged and mapped to the
  // exit code carried by the exception.
  int run(int argc, char** argv);

 private:
  Logger& logger_;
};

}  // namespace sis
