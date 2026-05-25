#pragma once

#include <cli/annotations.hpp>
#include <cli/concepts.hpp>
#include <cli/descriptors.hpp>
#include <cli/detail.hpp>
#include <cli/member_info.hpp>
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
    cli::member_info mi{memb};
    auto type = std::meta::type_of(memb);

    // classify a per-member helper substituted with the member type.
    auto cls_info = std::meta::substitute(
      ^^detail::classify_member,
      {
        std::meta::dealias(type)});
    auto cls =
      std::meta::extract<detail::member_classification (*)(std::meta::info)>(cls_info)(memb);

    auto invoke_fn = detail::bind_invoke<T>(memb, cls.kind);

    if (mi.is_positional) {
      positionals.emplace_back(
        positional_descriptor{
          .name = mi.long_name,
          .desc = mi.desc,
          .is_required = mi.is_required,
          .is_vector = cls.is_vector_member,
          .is_hidden = mi.is_hidden,
          .invoke = invoke_fn});
    } else {
      options.emplace_back(
        option_descriptor{
          .long_name = mi.long_name,
          .short_name = mi.short_char,
          .value_name = mi.value_name,
          .desc = mi.desc,
          .env_var = mi.env_var,
          .is_required = mi.is_required,
          .is_hidden = mi.is_hidden,
          .kind = cls.kind,
          .invoke = invoke_fn});
    }
  }

  // program-level annotations
  const char *prog_name = nullptr;
  if (auto a = detail::get_annotation<program>(^^T)) {
    prog_name = a->value;
  }
  const char *prog_ver = nullptr;
  if (auto a = detail::get_annotation<version>(^^T)) {
    prog_ver = a->value;
  }
  const char *prog_about = nullptr;
  if (auto a = detail::get_annotation<about>(^^T)) {
    prog_about = a->text;
  }
  const char *prog_epilog = nullptr;
  if (auto a = detail::get_annotation<epilog>(^^T)) {
    prog_epilog = a->text;
  }
  const char *prog_usage = nullptr;
  if (auto a = detail::get_annotation<usage>(^^T)) {
    prog_usage = a->text;
  }

  return program_descriptor{
    .name = prog_name,
    .version = prog_ver,
    .about = prog_about,
    .epilog = prog_epilog,
    .usage = prog_usage,
    .options = std::define_static_array(options),
    .positionals = std::define_static_array(positionals),
  };
}

} // namespace cli
