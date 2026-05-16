#pragma once

#include <cli/annotations.hpp>

#include <array>
#include <cstddef>
#include <string_view>

namespace cli {

// Numeric range validator. Inclusive on both ends.
//
//   [[=cli::range(1, 64)]] int jobs = 1;
template <class T>
struct range {
  T min;
  T max;
  consteval range(T lo, T hi) noexcept : min{lo}, max{hi} {}
};
template <class T>
range(T, T) -> range<T>;

// String-choice validator: the parsed value (rendered to string) must equal
// one of the listed options.
//
//   [[=cli::choices("json", "yaml", "toml")]] std::string fmt;
template <std::size_t N>
struct choices {
  std::array<cstr, N> values;

  template <class... Args>
  consteval explicit choices(Args... args) noexcept
    : values{cstr{std::string_view{args}}...} {}
};
template <class... Args>
choices(Args...) -> choices<sizeof...(Args)>;

// Custom validator. The function receives the parsed value and returns true
// to accept, false to reject. Reject path produces a parse_error.
//
// Lambdas can't be used as annotation values, so the function must be a
// named function (or static member function).
//
//   bool is_even(int v) { return v % 2 == 0; }
//   [[=cli::validate_with<&is_even>]] int n;
template <auto Fn>
struct validate_with {};

// Action callback. Invoked when the corresponding option is encountered on
// the command line. Receives a reference to the option struct so the action
// can mutate state, print, or call std::exit.
//
//   void print_build_info(MyOpts&) { std::println("commit {}", git_sha); }
//   [[=cli::on_match<&print_build_info>]] bool build_info = false;
template <auto Fn>
struct on_match {};

} // namespace cli
