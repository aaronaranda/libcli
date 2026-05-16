#pragma once

#include <istream>
#include <optional>
#include <type_traits>
#include <variant>
#include <vector>

namespace cli {

template <class T>
struct is_variant : std::false_type {};
template <class... Ts>
struct is_variant<std::variant<Ts...>> : std::true_type {};
template <class T>
inline constexpr bool is_variant_v = is_variant<T>::value;

template <class T>
struct is_optional : std::false_type {};
template <class T>
struct is_optional<std::optional<T>> : std::true_type {};
template <class T>
inline constexpr bool is_optional_v = is_optional<T>::value;

template <class T>
struct is_vector : std::false_type {};
template <class T, class A>
struct is_vector<std::vector<T, A>> : std::true_type {};
template <class T>
inline constexpr bool is_vector_v = is_vector<T>::value;

// A T is parsable as a single command-line value if it can be read from a
// std::stringstream. Skeleton: relax later when we hand-roll parsers per type.
template <class T>
concept stream_parsable = requires(std::istream& is, T& out) { is >> out; };

// The top-level type a user hands to cli::parse: either a struct of options,
// or a std::variant whose alternatives are option structs (subcommand set).
template <class T>
concept option_struct = std::is_class_v<T> && !is_variant_v<T>;

template <class T>
concept subcommand_set = is_variant_v<T>;

template <class T>
concept parseable_root = option_struct<T> || subcommand_set<T>;

} // namespace cli
