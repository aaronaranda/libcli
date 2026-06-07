#pragma once

#include <meta>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>

namespace cli::detail {

/**
 * @brief Gets the first annotation of type A or nullopt.
 *
 * @tparam A The annotation @see{src/cli/annotations.hpp}
 * @param info
 * @returns std::optional<A> nullopt if it doesn't exist.
 */
template <class A>
consteval auto get_annotation(std::meta::info info) -> std::optional<A> {
  auto anns = std::meta::annotations_of_with_type(info, ^^A);
  if (std::empty(anns)) {
    return std::nullopt;
  }
  if (std::size(anns) > 1) {
    throw std::meta::exception{"Duplicate annotation", info};
  }
  return std::meta::extract<A>(anns[0]);
}

/**
 * @brief Reflection of an annotation's single value field.
 *
 * Every value annotation (desc, long_name, program, ...) wraps exactly one
 * data member. This returns the reflection of that member, and rejects
 * annotations that don't have exactly one field at compile time.
 *
 * @tparam A The annotation @see{src/cli/annotations.hpp}
 */
template <class A>
consteval auto value_field() -> std::meta::info {
  constexpr auto ctx = std::meta::access_context::current();
  auto members = std::meta::nonstatic_data_members_of(^^A, ctx);
  if (std::size(members) != 1) {
    throw std::meta::exception{"annotation must have exactly one value field", ^^A};
  }
  return members[0];
}

/// The deduced type of annotation A's single value field.
template <class A>
using value_t = typename[:std::meta::type_of(value_field<A>()):];

/**
 * @brief Reads the value of annotation A on `info`, or nullopt.
 *
 * The return type is deduced from the annotation's field, so callers never
 * name it; the fallback is chosen at the call site via `.value_or(...)`.
 *
 * @tparam A The annotation @see{src/cli/annotations.hpp}
 * @param info
 * @returns std::optional<value_t<A>>
 */
template <class A>
consteval auto get_value(std::meta::info info) -> std::optional<value_t<A>> {
  if (auto ann = get_annotation<A>(info)) {
    return ann->[:value_field<A>():];
  }
  return std::nullopt;
}

/**
 * @brief Checks if a type has annotation that is Tag.
 *
 * @tparam Tag @see{src/cli/annotations.hpp} anything that ends with _tag.
 * @param info
 * @returns true if Tag exists on type.
 */
template <class Tag>
consteval auto has_tag(std::meta::info info) -> bool {
  return !std::meta::annotations_of_with_type(info, ^^Tag).empty();
}

// parse one stream-readable scalar into `out`.
template <class T>
auto stream_parse(std::string_view text, T &out) -> bool {
  if constexpr (std::is_same_v<T, std::string>) {
    out = std::string{text};
    return true;
  } else {
    auto iss = std::stringstream{std::string{text}};
    iss >> out;
    return !iss.fail();
  }
}

} // namespace cli::detail
