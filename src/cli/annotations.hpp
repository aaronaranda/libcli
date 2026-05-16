#pragma once

#include <meta>
#include <string_view>

// Annotation types attached to option-struct members and to option structs
// themselves via C++26 reflection annotations: `[[=cli::annotation_value]]`.
//
// All annotation types here must be *structural* (literal class type whose
// non-static data members are public and themselves structural) so they can
// appear as annotation values.
//
// NOTE: per P2996, the natural shape would be `struct desc { const char* text; };`
// initialized as `[[=cli::desc("foo")]]`. GCC 16.1.1 has two implementation gaps
// that block this:
//   1. `std::meta::extract<T>` throws "reflect_constant failed" when T has a
//      `const char*` member pointing to a string literal.
//   2. `std::meta::type_of(annotation_info)` returns a const-qualified type, so
//      `type_of(a) != ^^T` never matches without remove_cv.
// This file works around (1) by storing strings as `std::meta::info` produced by
// `reflect_constant_string`. The string is read back via the `view_of<>`
// variable template (which splices the info as an NTTP).
namespace cli {

struct cstr {
  std::meta::info storage;

  consteval cstr() noexcept
    : storage{} {}
  consteval cstr(std::string_view sv) noexcept
    : storage{std::meta::reflect_constant_string(sv)} {}
  // Direct from string literal: avoids the const char* -> string_view -> cstr
  // double-conversion that would otherwise block aggregate init like
  // `cli::desc("foo")`.
  consteval cstr(const char *str) noexcept
    : storage{std::meta::reflect_constant_string(std::string_view{str})} {}
};

// Splice a cstr value (passed as an NTTP) to the underlying string_view.
//
// Usage:
//   constexpr auto desc_ann = cli::detail::get_annotation<cli::desc>(memb);
//   if constexpr (desc_ann) {
//     std::string_view text = cli::view_of<desc_ann->text>;
//     ...
//   }
template <cstr S>
inline constexpr std::string_view view_of = std::string_view{[:S.storage:]};

// ===== Member-level value annotations =========================================

struct desc {
  cstr text;
};

struct short_name {
  char c;
};

struct long_name {
  cstr name;
};

// Placeholder shown for the option's value in help output, e.g. `--out PATH`.
struct value_name {
  cstr name;
};

// Fallback environment variable consulted when the option is not on the command line.
struct env {
  cstr name;
};

// ===== Member-level tag annotations ===========================================
// Use the inline-constexpr instance, e.g. `[[=cli::positional]]`.

struct positional_tag {};
inline constexpr positional_tag positional{};

struct required_tag {};
inline constexpr required_tag required{};

struct hidden_tag {};
inline constexpr hidden_tag hidden{};

// Increment a counter for each occurrence (e.g. `-vvv` -> 3 on an int member).
struct repeatable_tag {};
inline constexpr repeatable_tag repeatable{};

// When matched, prints help and exits successfully.
struct help_flag_tag {};
inline constexpr help_flag_tag help_flag{};

// When matched, prints the program's `cli::version` annotation and exits.
struct version_flag_tag {};
inline constexpr version_flag_tag version_flag{};

// ===== Program-level (struct-level) annotations ===============================
// Attach to the option struct itself. Also used on `std::variant` alternatives
// to give a subcommand its invocation name.

struct program {
  cstr value;
};

struct version {
  cstr value;
};

struct about {
  cstr text;
};

struct epilog {
  cstr text;
};

// Override the auto-synthesized `Usage:` line.
struct usage {
  cstr text;
};

} // namespace cli
