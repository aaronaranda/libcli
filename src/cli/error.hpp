#pragma once

#include <string>

namespace cli {

/**
 * @enum error_kind
 */
enum class error_kind {
  unknown_option,
  missing_value,
  parse_failure,
  validation_failure,
  missing_required,
  unknown_subcommand,
  missing_subcommand,
  too_many_positionals,
  bad_choice,
  out_of_range,
};

/**
 * @struct parse_error
 */
struct parse_error {
  error_kind kind;
  std::string message;
  std::string offending_arg;
};

} // namespace cli
