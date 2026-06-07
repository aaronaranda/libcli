#pragma once

#include <meta>
#include <string_view>

namespace cli {

/**
 * @name Member Level Value Annotations
 */

///@{

/**
 * @struct desc
 * @brief Define the description text of a cli option.
 */
struct desc {
  consteval desc(std::string_view str) noexcept
    : text{std::define_static_string(str)} {}

  const char *text;
};

/**
 * @struct short_name
 * @brief Define the shorted version of a command line option.
 *
 * @code{.cpp}
 * // allow '-v' for version
 * [[=cli::short_name('v')]] std::string_view version;
 * @endcode
 */
struct short_name {
  consteval short_name(char ch) noexcept
    : c{ch} {}

  char c;
};

/**
 * @struct long_name
 * @brief Define the longer version of a command line option.
 *
 * @code{.cpp}
 * // allow '-v' and '--vers' for version
 * [[=cli::short_name('v'),=cli::long_name("vers")]] std::string_view version;
 * @endcode *
 */
struct long_name {
  consteval long_name(std::string_view str) noexcept
    : name{std::define_static_string(str)} {}

  const char *name;
};

/**
 * @struct value_name
 * @brief Placeholder shown for the option's value in help output.
 *
 * @code{.cpp}
 * // displays '--out PATH' in help output
 * [[=cli::value_name("PATH")]] std::string out;
 * @endcode
 */
struct value_name {
  consteval value_name(std::string_view str) noexcept
    : name{std::define_static_string(str)} {}

  const char *name;
};

/**
 * @struct env
 * @brief Fallback to an environment variable when the option is not provided.
 *
 * @code{.cpp}
 * // use the value contained in $SHELL if '--shell' is not provided.
 * [[=cli::env("SHELL")]] std::string shell;
 * @endcode
 */
struct env {
  consteval env(std::string_view str) noexcept
    : name{std::define_static_string(str)} {}

  const char *name;
};
///@}

/**
 * @name Member Level Tag Annotations
 */

///@{

/**
 * @struct positional_tag
 */
struct positional_tag {};
inline constexpr positional_tag positional{};

/**
 * @struct required_tag
 */
struct required_tag {};
constexpr required_tag required{};

/**
 * @struct hidden_tag
 */
struct hidden_tag {};
inline constexpr hidden_tag hidden{};

/**
 * @struct repeatable_tag
 * @brief Increment a counter for each occurrence (e.g. `-vvv` -> 3 on an int member).
 */
struct repeatable_tag {};
inline constexpr repeatable_tag repeatable{};

/**
 * @struct help_tag
 * @brief When matched, prints help and exits successfully.
 */
struct help_flag_tag {};
inline constexpr help_flag_tag help_flag{};

/**
 * @struct version_tag
 * @brief When matched, prints the program's `cli::version` annotation and exits.
 */
struct version_flag_tag {};
inline constexpr version_flag_tag version_flag{};

///@}

/**
 * @name Program Level Annotations
 * @brief aka struct level annotations
 */

///@{

/**
 * @struct program
 * @brief Attach to the option struct itself. Also used on `std::variant` alternatives
 * to give a subcommand its invocation name.
 */
struct program {
  consteval program(std::string_view str) noexcept
    : value{std::define_static_string(str)} {}

  const char *value;
};

/**
 * @struct version
 */
struct version {
  consteval version(std::string_view str) noexcept
    : value{std::define_static_string(str)} {}

  const char *value;
};

/**
 * @struct about
 */
struct about {
  consteval about(std::string_view str) noexcept
    : text{std::define_static_string(str)} {}

  const char *text;
};

/**
 * @struct epilog
 */
struct epilog {
  consteval epilog(std::string_view str) noexcept
    : text{std::define_static_string(str)} {}

  const char *text;
};

/**
 * @struct usage
 * @brief Override the auto-synthesized `Usage:` line.
 */
struct usage {
  consteval usage(std::string_view str) noexcept
    : text{std::define_static_string(str)} {}

  const char *text;
};

///@}

} // namespace cli
