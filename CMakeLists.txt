cmake_minimum_required(VERSION 3.16)
project(sis VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Embed db/schema.sql into the binary as a raw string literal.
# This keeps the SQL in one place while still allowing the app to create
# its own schema idempotently at startup.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/db/schema.sql")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/db/schema.sql" SIS_SCHEMA_SQL)
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/schema_sql.hpp.in"
  "${CMAKE_CURRENT_BINARY_DIR}/generated/schema_sql.hpp"
  @ONLY
)

# libpqxx: prefer its CMake package, fall back to pkg-config on distributions
# that only ship the .pc file (for example Ubuntu 22.04).
find_package(libpqxx CONFIG QUIET)
if(TARGET libpqxx::pqxx)
  set(SIS_PQXX_TARGET libpqxx::pqxx)
else()
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBPQXX REQUIRED IMPORTED_TARGET libpqxx)
  set(SIS_PQXX_TARGET PkgConfig::LIBPQXX)
endif()

add_library(sis_core STATIC
  src/validation.cpp
  src/logger.cpp
  src/database.cpp
  src/cli.cpp
  src/app.cpp
)
target_include_directories(sis_core
  PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated"
)
target_link_libraries(sis_core PUBLIC ${SIS_PQXX_TARGET})
target_compile_definitions(sis_core PUBLIC SIS_VERSION="${PROJECT_VERSION}")

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)

include(CTest)
if(BUILD_TESTING)
  add_executable(sis_unit_tests tests/test_validation.cpp)
  target_link_libraries(sis_unit_tests PRIVATE sis_core)
  add_test(NAME unit COMMAND sis_unit_tests)

  add_executable(sis_integration_tests tests/test_database.cpp)
  target_link_libraries(sis_integration_tests PRIVATE sis_core)
  add_test(NAME integration COMMAND sis_integration_tests)
endif()

install(TARGETS sis RUNTIME DESTINATION bin)
