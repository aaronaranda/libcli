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
