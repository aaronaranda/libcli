#pragma once

#include <cli/annotations.hpp>
#include <cli/detail.hpp>
#include <meta>

namespace cli {

/**
 * @struct member_info
 * @brief All annotation-derived facts about one option-struct member.
 *
 * Computed once at compile time in the consteval constructor so the parser
 * and help printer don't repeatedly call `has_tag` / `get_annotation` on the
 * same member reflection.
 *
 * Construct from the member's reflection inside a constexpr/consteval
 * context:
 *
 * @code{.cpp}
 * template for (constexpr auto memb : nonstatic_data_members_of(^^Opts, ctx)) {
 *   constexpr cli::member_info mi{memb};
 *   if constexpr (mi.is_required) { ... }
 *   std::println("--{}", mi.long_name);
 * }
 * @endcode
 *
 * Every field is a constant expression on a constexpr-constructed instance,
 * so `if constexpr (mi.is_required)` works at compile time.
 */
struct member_info final {
  consteval member_info(std::meta::info info)
    : is_positional{detail::has_tag<positional_tag>(info)},
      is_required{detail::has_tag<required_tag>(info)},
      is_hidden{detail::has_tag<hidden_tag>(info)},
      is_repeat{detail::has_tag<repeatable_tag>(info)},
      is_help{detail::has_tag<help_flag_tag>(info)},
      is_version{detail::has_tag<version_flag_tag>(info)},
      long_name{[&] consteval -> const char * {
        if (auto ln = detail::get_annotation<cli::long_name>(info)) {
          return ln->name;
        }
        return std::define_static_string(std::meta::identifier_of(info));
      }()},
      short_char{[&] consteval -> char {
        if (auto sn = detail::get_annotation<cli::short_name>(info)) {
          return sn->c;
        }
        return std::meta::identifier_of(info)[0];
      }()},
      value_name{[&] consteval -> const char * {
        auto vn = detail::get_annotation<cli::value_name>(info);
        return vn ? vn->name : nullptr;
      }()},
      desc{[&] consteval -> const char * {
        auto d = detail::get_annotation<cli::desc>(info);
        return d ? d->text : nullptr;
      }()},
      env_var{[&] consteval -> const char * {
        auto e = detail::get_annotation<cli::env>(info);
        return e ? e->name : nullptr;
      }()} {}

  bool is_positional = false;
  bool is_required = false;
  bool is_hidden = false;
  bool is_repeat = false;
  bool is_help = false;
  bool is_version = false;

  // Always resolved: falls back to the member identifier / its first
  // character when the corresponding annotation is absent.
  const char *long_name = nullptr;
  char short_char = '\0';

  // Nullable: `nullptr` means the user did not attach the annotation.
  const char *value_name = nullptr;
  const char *desc = nullptr;
  const char *env_var = nullptr;
};

} // namespace cli
