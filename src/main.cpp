#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

#include "sis/app.hpp"
#include "sis/errors.hpp"
#include "sis/logger.hpp"

int main(int argc, char** argv) {
  try {
    // Flush after every insertion so stdout and the log lines on stderr stay
    // in the same order even when output is redirected to a file or a pipe.
    std::cout << std::unitbuf;

    sis::LogLevel level = sis::LogLevel::Info;
    if (const char* value = std::getenv("SIS_LOG_LEVEL"); value != nullptr) {
      level = sis::Logger::parse_level(value);
    }

    std::string log_file;
    if (const char* value = std::getenv("SIS_LOG_FILE"); value != nullptr) {
      log_file = value;
    }

    sis::Logger logger(level, log_file);
    sis::App app(logger);
    return app.run(argc, argv);
  } catch (const sis::SisError& error) {
    std::cerr << "error: " << error.what() << '\n';
    return error.exit_code();
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << '\n';
    return 1;
  }
}
