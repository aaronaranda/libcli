#pragma once

#include <span>
#include <string_view>

/**
 * Descriptors are compile time built descriptions of how to parse command line options.
 */

namespace cli {

/**
 * @enum option_kind
 * @brief Discriminator for the bound `invoke` function on an `option_descriptor`.
 * Determines how the parser interacts with the option.
 */
enum class option_kind {
  /** @brief Option that doesn't need a value, just checked for presence. */
  bool_flag,
  /** @brief Option that takes a single value. */
  scalar,
  /** @brief Option where the value is appended to a range member. */
  vector,
  /** @brief Option that increments with presence, like `-vvv`. */
  counter,
  /** @brief Option is used to get help. */
  help,
  /** @brief Option is used to get the version. */
  version,
};

/**
 * @struct option_descriptor
 * @brief Describes one command line option.
 */
struct option_descriptor {
  /** @brief Long form (like `--version`). Falls back to member identifier.  */
  const char *long_name;
  /** @brief Canonical short form. Falls back to `long_name[0]`. */
  char short_name;

  /** @brief Placeholder shown after in the option in the help output (like `--out PATH`). */
  const char *value_name;

  /** @brief One-line description shown in help output. */
  const char *desc;

  /** @brief Environment variable to use to get the value when the option is not present. */
  const char *env_var;

  // Tags

  /** @brief Option must be provided by the user. */
  bool is_required;

  bool is_hidden;

  option_kind kind;

  /**
   * @brief Bound parser / setter / action for this option.
   *
   * Signature is uniform across `option_kind` values so the runtime loop
   * can call through a single pointer:
   *
   * @param opts `T*` cast to `void*` where `T` is the user's option.
   * @param value argv value when `kind` is `scalar` or `vector`, otherwise unused.
   * @returns true on success, false on parse / validation failure.
   */
  bool (*invoke)(void *opts, std::string_view value);
};

/**
 * @struct positional_descriptor
 * @brief One row of the parse plan describing a positional argument.
 */
struct positional_descriptor {
  /** @brief The member identifier used in the help output and error messages. */
  const char *name;
  /** @brief One-line description shown in help output. */
  const char *desc;

  bool is_required;
  /** @brief If true, this positional consumes all remaining argv slots. */
  bool is_vector;
  bool is_hidden;

  /**
   * @brief Parse one positional argv slot into the bound member.
   * Same as `option_descriptor::invoke`.
   *
   * @param opts `T*` cast to `void*`.
   * @param value
   * @returns true on success.
   */
  bool (*invoke)(void *opts, std::string_view value);
};

/**
 * @struct program_descriptor
 * @brief Compile-time description of how to parse a given option struct `T`.
 */
struct program_descriptor {
  /** @brief Program name from `cli::program` or null to derive from `argv[0]`. */
  const char *name;
  /** @brief Value of `cli::version(...)`. */
  const char *version;
  /** @brief Value of `cli::about(...)`. */
  const char *about;
  /** @brief Value of `cli::epilog(...)`. */
  const char *epilog;
  /** @brief Value of `cli::usage(...)`. */
  const char *usage;

  std::span<const option_descriptor> options;
  std::span<const positional_descriptor> positionals;
};

} // namespace cli
