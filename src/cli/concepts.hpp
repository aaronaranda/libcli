#pragma once

#include <istream>
#include <meta>
#include <variant>

namespace cli {

/**
 * @concept specialization_of
 * @brief True iff `T` is a specialization of class template `Tmpl`.
 *
 * Uses C++26 reflection (`std::meta::template_of`) instead of the classic
 * partial-specialization detection idiom. Handles templates with non-type or
 * template-template parameters that the partial-specialization form can't
 * match (e.g. `std::array`).
 */
template <class T, template <class...> class Tmpl>
concept specialization_of =
  std::meta::has_template_arguments(^^T) and std::meta::template_of(^^T) == ^^Tmpl;

template <class T>
concept is_variant = specialization_of<T, std::variant>;

template <class T>
concept is_optional = specialization_of<T, std::optional>;

template <class T>
concept is_vector = specialization_of<T, std::vector>;

template <class T>
concept is_flag = std::meta::is_same_type(^^T, ^^bool);

/**
 * @concept stream_parsable
 * @brief A `T` is parsable as a single command-line value if it can be read
 *        from a `std::stringstream`. Skeleton: relax later when we hand-roll
 *        parsers per type.
 */
template <class T>
concept stream_parsable = requires(std::istream &is, T &out) { is >> out; };

/**
 * @concept option_struct
 * @brief The top-level type a user hands to `cli::parse`: a struct of options
 *        (i.e. not a subcommand set).
 */
template <class T>
concept option_struct = std::is_class_v<T> and not is_variant<T>;

/**
 * @concept subcommand_set
 * @brief A `std::variant` whose alternatives are option structs.
 */
template <class T>
concept subcommand_set = is_variant<T>;

/**
 * @concept parseable_root
 * @brief Either an option struct or a subcommand set.
 */
template <class T>
concept parseable_root = option_struct<T> or subcommand_set<T>;

} // namespace cli
