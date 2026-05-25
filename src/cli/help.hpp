#pragma once

#include <array>
#include <cli/annotations.hpp>
#include <cli/concepts.hpp>
#include <cli/detail.hpp>
#include <cli/member_info.hpp>
#include <cstddef>
#include <filesystem>
#include <meta>
#include <print>
#include <string>
#include <string_view>
#include <variant>

namespace cli::detail {

// Compute the program (or subcommand) name: explicit `cli::program` annotation
// if present, otherwise basename(argv0).
template <class T>
auto resolve_program_name(std::string_view argv0) -> std::string {
  if constexpr (constexpr auto pn = get_annotation<program>(^^T); pn) {
    return std::string{pn->value};
  } else {
    return std::filesystem::path{std::string{argv0}}.filename().string();
  }
}

} // namespace cli::detail

namespace cli {

// Print formatted help for an option struct or subcommand-set T to stdout.
//
// Sections (each omitted when there is nothing to show):
//   <program>
//   <about>
//   Usage: <usage> | synthesized
//   Positional arguments:
//   Options:
//   Subcommands:
//   <epilog>
template <class T>
auto print_help(std::string_view argv0) -> void {
  constexpr auto ctx = std::meta::access_context::current();
  auto prog = detail::resolve_program_name<T>(argv0);

  std::println("\n{}", prog);

  if constexpr (constexpr auto ab = detail::get_annotation<about>(^^T); ab) {
    std::println("\n{}", ab->text);
  }

  std::println("");
  if constexpr (constexpr auto us = detail::get_annotation<usage>(^^T); us) {
    std::println("Usage: {}", us->text);
  } else if constexpr (is_variant_v<T>) {
    std::println("Usage: {} <subcommand> [options]", prog);
  } else {
    std::println("Usage: {} [options]", prog);
  }

  if constexpr (is_variant_v<T>) {
    std::println("\nSubcommands:");
    template for (constexpr std::size_t I : [] {
                    std::array<std::size_t, std::variant_size_v<T>> arr{};
                    for (std::size_t i = 0; i < arr.size(); ++i) {
                      arr[i] = i;
                    }
                    return arr;
                  }()) {
      using Alt = std::variant_alternative_t<I, T>;
      constexpr auto alt_refl = std::meta::dealias(^^Alt);
      constexpr auto alt_program = detail::get_annotation<program>(alt_refl);
      constexpr auto alt_about = detail::get_annotation<about>(alt_refl);

      std::string_view alt_name =
        alt_program ? std::string_view{alt_program->value} : std::meta::identifier_of(alt_refl);
      std::string_view alt_text = alt_about ? std::string_view{alt_about->text} : "";
      std::println("  {:<20} {}", alt_name, alt_text);
    }
  } else {
    bool any_pos = false;
    template for (constexpr auto memb :
                  std::define_static_array(std::meta::nonstatic_data_members_of(^^T, ctx))) {
      constexpr cli::member_info mi{memb};
      if constexpr (mi.is_positional && !mi.is_hidden) {
        if (!any_pos) {
          std::println("\nPositional arguments:");
          any_pos = true;
        }
        std::println("  {:<20} {}", mi.long_name, mi.desc ? mi.desc : "");
      }
    }

    std::println("\nOptions:");
    template for (constexpr auto memb :
                  std::define_static_array(std::meta::nonstatic_data_members_of(^^T, ctx))) {
      constexpr cli::member_info mi{memb};
      if constexpr (!mi.is_positional && !mi.is_hidden) {
        std::string label;
        label += '-';
        label += mi.short_char;
        label += ", --";
        label += mi.long_name;
        if (mi.value_name) {
          label += ' ';
          label += mi.value_name;
        }
        std::println("  {:<28} {}", label, mi.desc ? mi.desc : "");
      }
    }
  }

  if constexpr (constexpr auto ep = detail::get_annotation<epilog>(^^T); ep) {
    std::println("\n{}", ep->text);
  }
  std::println("");
}

} // namespace cli
