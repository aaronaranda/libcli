#pragma once

#include <meta>
#include <optional>

// Reflection helpers shared by help.hpp, parse.hpp, and member_info.hpp.
// Kept in its own header so member_info.hpp can use them without pulling in
// the full help.hpp transitive graph.
namespace cli::detail {

// Return the first annotation of type A on `refl`, or std::nullopt.
template <class A>
consteval auto get_annotation(std::meta::info refl) -> std::optional<A> {
  auto anns = std::meta::annotations_of_with_type(refl, ^^A);
  if (std::empty(anns)) {
    return std::nullopt;
  }
  if (std::size(anns) > 1) {
    throw std::meta::exception{"Duplicate annotation", refl};
  }
  return std::meta::extract<A>(anns[0]);
}

// True iff `refl` carries any annotation whose type is Tag.
template <class Tag>
consteval auto has_tag(std::meta::info refl) -> bool {
  return !std::meta::annotations_of_with_type(refl, ^^Tag).empty();
}

} // namespace cli::detail
