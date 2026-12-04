#include "test_framework.hpp"

#include <string>

#include "sis/errors.hpp"
#include "sis/validation.hpp"

using sis::ValidationError;

TEST(valid_id_is_accepted) { sis::validation::validate_id(1001); }

TEST(zero_id_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_id(0), ValidationError);
}

TEST(negative_id_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_id(-5), ValidationError);
}

TEST(valid_name_is_trimmed) {
  CHECK_EQ(sis::validation::validate_name("  Ali  ", "name"),
           std::string("Ali"));
}

TEST(empty_name_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_name("   ", "name"),
                  ValidationError);
}

TEST(long_name_is_rejected) {
  CHECK_THROWS_AS(
      sis::validation::validate_name(std::string(101, 'a'), "name"),
      ValidationError);
}

TEST(control_character_in_name_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_name(std::string("Ali\n"), "name"),
                  ValidationError);
}

TEST(valid_department_is_trimmed) {
  CHECK_EQ(sis::validation::validate_department("  CSE  "),
           std::string("CSE"));
}

TEST(empty_department_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_department("  "),
                  ValidationError);
}

TEST(valid_email_is_accepted) {
  sis::validation::validate_email("ali.yilmaz@school.edu");
}

TEST(email_without_at_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_email("ali.school.edu"),
                  ValidationError);
}

TEST(email_without_domain_dot_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_email("ali@school"),
                  ValidationError);
}

TEST(email_with_space_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_email("ali yilmaz@school.edu"),
                  ValidationError);
}

TEST(email_with_double_dot_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_email("ali..yilmaz@school.edu"),
                  ValidationError);
}

TEST(email_with_leading_dot_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_email(".ali@school.edu"),
                  ValidationError);
}

TEST(email_with_trailing_dot_in_local_part_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_email("ali.@school.edu"),
                  ValidationError);
}

TEST(email_with_domain_double_dot_is_rejected) {
  CHECK_THROWS_AS(sis::validation::validate_email("ali@school..edu"),
                  ValidationError);
}

TEST(email_is_normalized_to_lowercase) {
  CHECK_EQ(sis::validation::normalize_email("  Ali.Yilmaz@School.EDU  "),
           std::string("ali.yilmaz@school.edu"));
}

TEST(trim_removes_surrounding_whitespace) {
  CHECK_EQ(sis::validation::trim("  CSE  "), std::string("CSE"));
}

TEST_MAIN()
