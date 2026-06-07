#pragma once

#include <cli/annotations.hpp>
#include <cli/concepts.hpp>
#include <cli/descriptors.hpp>
#include <cli/detail.hpp>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <meta>
#include <string_view>
#include <type_traits>
#include <vector>

// Compile-time construction of the parse plan for an option struct.

// `build<T>()` returns a `program_descriptor` whose option and
// positional spans point at static-storage arrays. Each descriptor's
// `invoke` field is a function pointer minted by `std::meta::substitute`
// + `std::meta::extract` on one of the typed `invoke_*` templates below.
namespace cli::detail {

template <class T, std::meta::info M>
auto invoke_bool(void *opts, std::string_view /*value*/) -> bool {
  static_cast<T *>(opts)->[:M:] = true;
  return true;
}

template <class T, std::meta::info M>
auto invoke_scalar(void *opts, std::string_view value) -> bool {
  return stream_parse(value, static_cast<T *>(opts)->[:M:]);
}

template <class T, std::meta::info M>
auto invoke_vector(void *opts, std::string_view value) -> bool {
  using Member = typename[:std::meta::type_of(M):];
  typename Member::value_type tmp{};
  if (!stream_parse(value, tmp)) {
    return false;
  }
  (static_cast<T *>(opts)->[:M:]).push_back(std::move(tmp));
  return true;
}

template <class T, std::meta::info M>
auto invoke_counter(void *opts, std::string_view /*value*/) -> bool {
  ++(static_cast<T *>(opts)->[:M:]);
  return true;
}

// catches help and version which will be handled elsewhere
template <class T, std::meta::info M>
auto invoke_noop(void * /*opts*/, std::string_view /*value*/) -> bool {
  return true;
}

// classify a member by its type + tag annotations into an option_kind
struct member_classification {
  option_kind kind;
  bool is_vector_member;
};

template <class Member>
consteval auto classify_member(std::meta::info memb) -> member_classification {
  if (has_tag<help_flag_tag>(memb)) {
    return {.kind = option_kind::help, .is_vector_member = false};
  }

  if (has_tag<version_flag_tag>(memb)) {
    return {.kind = option_kind::version, .is_vector_member = false};
  }

  if constexpr (std::meta::is_same_type(^^Member, ^^bool)) {
    return {.kind = option_kind::bool_flag, .is_vector_member = false};
  } else if constexpr (is_vector<Member>) {
    return {.kind = option_kind::vector, .is_vector_member = true};
  } else if constexpr (std::meta::is_integral_type(^^Member)) {
    if (has_tag<repeatable_tag>(memb)) {
      return {.kind = option_kind::counter, .is_vector_member = false};
    }
    return {.kind = option_kind::scalar, .is_vector_member = false};
  } else {
    return {.kind = option_kind::scalar, .is_vector_member = false};
  }
}

// pick the right invoke_* template for a member's classified kind.
consteval auto invoke_template_for(option_kind kind) -> std::meta::info {
  switch (kind) {
    case option_kind::bool_flag:
      return ^^invoke_bool;
    case option_kind::scalar:
      return ^^invoke_scalar;
    case option_kind::vector:
      return ^^invoke_vector;
    case option_kind::counter:
      return ^^invoke_counter;
    case option_kind::help:
    case option_kind::version:
      return ^^invoke_noop;
  }
  return ^^invoke_noop;
}

// create the typed invoke function pointer for (T, member, kind).
template <class T>
consteval auto bind_invoke(std::meta::info memb, option_kind kind)
  -> bool (*)(void *, std::string_view) {
  auto tmpl = invoke_template_for(kind);
  auto fn = std::meta::substitute(tmpl, {^^T, std::meta::reflect_constant(memb)});
  return std::meta::extract<bool (*)(void *, std::string_view)>(fn);
}

// long_name annotation, falling back to the member identifier.
consteval auto resolve_long_name(std::meta::info info) -> const char * {
  return get_value<long_name>(info).value_or(
    std::define_static_string(std::meta::identifier_of(info)));
}

} // namespace cli::detail

namespace cli {

/**
 * @brief Build the compile-time parse plan for an option struct `T`.
 *
 * Walks `T`'s nonstatic data members, classifies each one, and associates the
 * typed invoke function pointer via `std::meta::substitute`, and packages
 * everything into a `program_descriptor` whose spans point at static
 * storage promoted by `std::meta::define_static_array`.
 */
template <option_struct T>
consteval auto build() -> program_descriptor {
  constexpr auto ctx = std::meta::access_context::current();

  std::vector<option_descriptor> options;
  std::vector<positional_descriptor> positionals;

  for (auto memb : std::meta::nonstatic_data_members_of(^^T, ctx)) {
    auto type = std::meta::type_of(memb);

    // classify a per-member helper substituted with the member type.
    auto cls_info = std::meta::substitute(
      ^^detail::classify_member,
      {
        std::meta::dealias(type)});
    auto cls =
      std::meta::extract<detail::member_classification (*)(std::meta::info)>(cls_info)(memb);

    auto invoke_fn = detail::bind_invoke<T>(memb, cls.kind);

    if (detail::has_tag<positional_tag>(memb)) {
      positionals.emplace_back(
        positional_descriptor{
          .name = detail::resolve_long_name(memb),
          .desc = detail::get_value<desc>(memb).value_or(nullptr),
          .is_required = detail::has_tag<required_tag>(memb),
          .is_vector = cls.is_vector_member,
          .is_hidden = detail::has_tag<hidden_tag>(memb),
          .invoke = invoke_fn});
    } else {
      options.emplace_back(
        option_descriptor{
          .long_name = detail::resolve_long_name(memb),
          .short_name =
            detail::get_value<short_name>(memb).value_or(std::meta::identifier_of(memb)[0]),
          .value_name = detail::get_value<value_name>(memb).value_or(nullptr),
          .desc = detail::get_value<desc>(memb).value_or(nullptr),
          .env_var = detail::get_value<env>(memb).value_or(nullptr),
          .is_required = detail::has_tag<required_tag>(memb),
          .is_hidden = detail::has_tag<hidden_tag>(memb),
          .kind = cls.kind,
          .invoke = invoke_fn});
    }
  }

  // program-level annotations
  return program_descriptor{
    .name = detail::get_value<program>(^^T).value_or(nullptr),
    .version = detail::get_value<version>(^^T).value_or(nullptr),
    .about = detail::get_value<about>(^^T).value_or(nullptr),
    .epilog = detail::get_value<epilog>(^^T).value_or(nullptr),
    .usage = detail::get_value<usage>(^^T).value_or(nullptr),
    .options = std::define_static_array(options),
    .positionals = std::define_static_array(positionals),
  };
}

} // namespace cli
