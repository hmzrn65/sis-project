#pragma once

#include <string>

namespace sis {

struct Student {
  long long id{};
  std::string name;
  std::string surname;
  std::string department;
  std::string email;
};

}  // namespace sis
