#pragma once

#include <array>
#include <cli/annotations.hpp>
#include <cli/builder.hpp>
#include <cli/concepts.hpp>
#include <cli/descriptors.hpp>
#include <cli/detail.hpp>
#include <cstddef>
#include <filesystem>
#include <meta>
#include <print>
#include <ranges>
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
//   Commands:
//   <epilog>
template <class T>
auto print_help(std::string_view argv0) -> void {
  auto prog = detail::resolve_program_name<T>(argv0);

  std::println("\n{}", prog);

  if constexpr (constexpr auto ab = detail::get_annotation<about>(^^T); ab) {
    std::println("\n{}", ab->text);
  }

  std::println("");
  if constexpr (constexpr auto us = detail::get_annotation<usage>(^^T); us) {
    std::println("Usage: {}", us->text);
  } else if constexpr (is_variant<T>) {
    std::println("Usage: {} <command> [options]", prog);
  } else {
    std::println("Usage: {} [options]", prog);
  }

  if constexpr (is_variant<T>) {
    //  each variant alternative is its own subcommand
    std::println("\nCommands:");
    template for (constexpr std::size_t I : std::views::iota(0uz, std::meta::variant_size(^^T))) {
      constexpr auto Alt = std::meta::variant_alternative(I, ^^T);
      constexpr auto alt_refl = std::meta::dealias(Alt);
      constexpr auto alt_program = detail::get_annotation<program>(alt_refl);
      constexpr auto alt_about = detail::get_annotation<about>(alt_refl);

      std::string_view alt_name =
        alt_program ? std::string_view{alt_program->value} : std::meta::identifier_of(alt_refl);
      std::string_view alt_text = alt_about ? std::string_view{alt_about->text} : "";
      std::println("  {:<20} {}", alt_name, alt_text);
    }
  } else {
    static constexpr auto plan = cli::build<T>();

    bool any_pos = false;
    for (const auto &pos : plan.positionals) {
      if (pos.is_hidden) {
        continue;
      }
      if (!any_pos) {
        std::println("\nPositional arguments:");
        any_pos = true;
      }
      std::println("  {:<20} {}", pos.name, pos.desc != nullptr ? pos.desc : "");
    }

    std::println("\nOptions:");
    for (const auto &opt : plan.options) {
      if (opt.is_hidden) {
        continue;
      }
      std::string label;
      label += '-';
      label += opt.short_name;
      label += ", --";
      label += opt.long_name;
      if (opt.value_name != nullptr) {
        label += ' ';
        label += opt.value_name;
      }
      std::println("  {:<28} {}", label, opt.desc != nullptr ? opt.desc : "");
    }
  }

  if constexpr (constexpr auto ep = detail::get_annotation<epilog>(^^T); ep) {
    std::println("\n{}", ep->text);
  }
  std::println("");
}

} // namespace cli
