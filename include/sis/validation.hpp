#pragma once

#include <string>

namespace sis::validation {

// Removes leading and trailing whitespace.
std::string trim(std::string value);

// Trims and lowercases an email address. It does not validate it.
std::string normalize_email(std::string email);

void validate_id(long long id);

// Trims the value, validates it and returns the normalized value.
std::string validate_name(std::string value, const std::string& field);
std::string validate_department(std::string value);

void validate_email(const std::string& email);

}  // namespace sis::validation
