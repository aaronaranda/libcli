#pragma once

#include <array>
#include <cli/annotations.hpp>
#include <cstddef>
#include <string_view>

namespace cli {

/**
 * @struct range
 * @brief Range validator for numeric values (inclusive).
 *
 * @code{.cpp}
 * [[=cli::range(1, 64)]] int jobs = 1; *
 * @endcode
 */
template <class T>
struct range {
  consteval range(T lo, T hi) noexcept
    : min{lo},
      max{hi} {}

  T min;
  T max;
};

template <class T>
range(T, T) -> range<T>;

/**
 * @struct choices
 * @brief string-choice validator. The parsed value must equal one of the listed options.
 * @tparam N number of choices
 *
 * @code{.cpp}
 * [[=cli::choices("json", "yaml", "toml")]] std::string fmt;
 * @endcode
 */
template <std::size_t N>
struct choices {
  std::array<const char *, N> values;

  template <class... Args>
  consteval explicit choices(Args... args) noexcept
    : values{std::define_static_string(std::string_view{args})...} {}
};
template <class... Args>
choices(Args...) -> choices<sizeof...(Args)>;

/**
 * @struct validate_with
 * @brief Custom validator. The function receives the parsed value and returns true
 * to accept, false to reject. Reject path produces a parse_error.
 * Lambdas can't be used as annotation values, so the function must be a
 * named function (or static member function).
 *
 * @tparam Fn
 *
 * @code{.cpp}
 * bool is_even(int v) { return v % 2 == 0; }
 * [[=cli::validate_with<&is_even>]] int n;
 * @endcode
 */
template <auto Fn>
struct validate_with {};

/**
 * @struct on_match
 * @brief Action callback. Invoked when the corresponding option is encountered on
 * the command line. Receives a reference to the option struct so the action
 * can mutate state, print, or call std::exit.
 *
 * @code{.cpp}
 * void print_build_info(MyOpts&) { std::println("commit {}", git_sha); }
 * [[=cli::on_match<&print_build_info>]] bool build_info = false;
 * @endcode
 */
template <auto Fn>
struct on_match {};

} // namespace cli
