#pragma once

#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace sis::test {

struct Failure : std::exception {
  std::string message;

  explicit Failure(std::string text) : message(std::move(text)) {}

  [[nodiscard]] const char* what() const noexcept override {
    return message.c_str();
  }
};

struct TestCase {
  std::string name;
  void (*function)();
};

inline std::vector<TestCase>& registry() {
  static std::vector<TestCase> tests;
  return tests;
}

struct Registrar {
  Registrar(const char* name, void (*function)()) {
    registry().push_back(TestCase{name, function});
  }
};

inline int run_all() {
  int failures = 0;
  for (const auto& test : registry()) {
    std::cout << "[ RUN      ] " << test.name << '\n';
    try {
      test.function();
      std::cout << "[       OK ] " << test.name << '\n';
    } catch (const Failure& failure) {
      ++failures;
      std::cout << "[  FAILED  ] " << test.name << "\n"
                << failure.what() << '\n';
    } catch (const std::exception& error) {
      ++failures;
      std::cout << "[  FAILED  ] " << test.name
                << "\nunexpected exception: " << error.what() << '\n';
    } catch (...) {
      ++failures;
      std::cout << "[  FAILED  ] " << test.name << "\nunknown exception\n";
    }
  }

  const int total = static_cast<int>(registry().size());
  std::cout << "\n" << (total - failures) << "/" << total << " tests passed.\n";
  return failures == 0 ? 0 : 1;
}

}  // namespace sis::test

#define SIS_TEST_CONCAT_IMPL(first, second) first##second
#define SIS_TEST_CONCAT(first, second) SIS_TEST_CONCAT_IMPL(first, second)

#define TEST(name)                                                         \
  static void name();                                                      \
  [[maybe_unused]] static ::sis::test::Registrar SIS_TEST_CONCAT(          \
      name, _registrar)(#name, name);                                      \
  static void name()

#define CHECK(condition)                                                   \
  do {                                                                     \
    if (!(condition)) {                                                    \
      std::ostringstream sis_check_stream;                                 \
      sis_check_stream << __FILE__ << ":" << __LINE__                      \
                       << ": CHECK failed: " #condition;                   \
      throw ::sis::test::Failure(sis_check_stream.str());                  \
    }                                                                      \
  } while (false)

#define CHECK_EQ(actual, expected)                                         \
  do {                                                                     \
    const auto& sis_actual = (actual);                                     \
    const auto& sis_expected = (expected);                                 \
    if (!(sis_actual == sis_expected)) {                                   \
      std::ostringstream sis_check_stream;                                 \
      sis_check_stream << __FILE__ << ":" << __LINE__                      \
                       << ": CHECK_EQ failed: " #actual " == " #expected   \
                       << "\n  actual:   " << sis_actual                   \
                       << "\n  expected: " << sis_expected;                \
      throw ::sis::test::Failure(sis_check_stream.str());                  \
    }                                                                      \
  } while (false)

#define CHECK_THROWS_AS(expression, exception_type)                        \
  do {                                                                     \
    bool sis_thrown = false;                                               \
    try {                                                                  \
      (void)(expression);                                                  \
    } catch (const exception_type&) {                                      \
      sis_thrown = true;                                                   \
    } catch (...) {                                                        \
    }                                                                      \
    if (!sis_thrown) {                                                     \
      std::ostringstream sis_check_stream;                                 \
      sis_check_stream << __FILE__ << ":" << __LINE__                      \
                       << ": CHECK_THROWS_AS failed: " #expression         \
                       << " did not throw " #exception_type;               \
      throw ::sis::test::Failure(sis_check_stream.str());                  \
    }                                                                      \
  } while (false)

#define TEST_MAIN() \
  int main() { return ::sis::test::run_all(); }
