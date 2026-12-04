#include "sis/validation.hpp"

#include <algorithm>
#include <cctype>
#include <regex>
#include <utility>

#include "sis/errors.hpp"

namespace sis::validation {
namespace {

constexpr std::size_t kMaxNameLength = 100;
constexpr std::size_t kMaxEmailLength = 254;

bool has_control_characters(const std::string& value) {
  for (unsigned char character : value) {
    if (std::iscntrl(character) != 0) {
      return true;
    }
  }
  return false;
}

void validate_email_domain(const std::string& domain) {
  if (domain.empty() || domain.front() == '.' || domain.back() == '.' ||
      domain.find("..") != std::string::npos) {
    throw ValidationError("invalid email address");
  }

  std::size_t start = 0;
  while (start < domain.size()) {
    const std::size_t dot = domain.find('.', start);
    const std::size_t end = dot == std::string::npos ? domain.size() : dot;
    const std::string label = domain.substr(start, end - start);
    if (label.empty() || label.front() == '-' || label.back() == '-') {
      throw ValidationError("invalid email address");
    }
    if (dot == std::string::npos) {
      break;
    }
    start = dot + 1;
  }
}

}  // namespace

std::string trim(std::string value) {
  const auto is_space = [](unsigned char character) {
    return std::isspace(character) != 0;
  };
  const auto begin = std::find_if_not(value.begin(), value.end(), is_space);
  const auto end = std::find_if_not(value.rbegin(), value.rend(), is_space).base();
  if (begin >= end) {
    return {};
  }
  return std::string(begin, end);
}

std::string normalize_email(std::string email) {
  email = trim(std::move(email));
  std::transform(email.begin(), email.end(), email.begin(),
                 [](unsigned char character) {
                   return static_cast<char>(std::tolower(character));
                 });
  return email;
}

void validate_id(long long id) {
  if (id <= 0) {
    throw ValidationError("id must be a positive integer");
  }
}

std::string validate_name(std::string value, const std::string& field) {
  // Check before trimming: a trailing newline must not silently disappear.
  if (has_control_characters(value)) {
    throw ValidationError(field + " contains invalid control characters");
  }
  value = trim(std::move(value));
  if (value.empty()) {
    throw ValidationError(field + " must not be empty");
  }
  if (value.size() > kMaxNameLength) {
    throw ValidationError(field + " must be at most 100 characters");
  }
  return value;
}

std::string validate_department(std::string value) {
  if (has_control_characters(value)) {
    throw ValidationError("department contains invalid control characters");
  }
  value = trim(std::move(value));
  if (value.empty()) {
    throw ValidationError("department must not be empty");
  }
  if (value.size() > kMaxNameLength) {
    throw ValidationError("department must be at most 100 characters");
  }
  return value;
}

void validate_email(const std::string& email) {
  if (email.empty()) {
    throw ValidationError("email must not be empty");
  }
  if (email.size() > kMaxEmailLength) {
    throw ValidationError("email is too long");
  }
  if (has_control_characters(email)) {
    throw ValidationError("email contains invalid control characters");
  }

  const std::size_t at = email.find('@');
  if (at == std::string::npos || at == 0 || at + 1 >= email.size()) {
    throw ValidationError("invalid email address");
  }

  const std::string local = email.substr(0, at);
  if (local.front() == '.' || local.back() == '.' ||
      local.find("..") != std::string::npos) {
    throw ValidationError("invalid email address");
  }

  static const std::regex pattern(
      R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)");
  if (!std::regex_match(email, pattern)) {
    throw ValidationError("invalid email address");
  }

  validate_email_domain(email.substr(at + 1));
}

}  // namespace sis::validation
