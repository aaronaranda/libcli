#pragma once

#include <array>
#include <cli/annotations.hpp>
#include <cli/concepts.hpp>
#include <cstddef>
#include <filesystem>
#include <meta>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <variant>

namespace cli::detail {

// Return the first annotation of type A on r, or std::nullopt.
template <class A>
consteval auto get_annotation(std::meta::info refl) -> std::optional<A> {
  auto anns = std::meta::annotations_of_with_type(refl, ^^A);
  if (anns.empty()) {
    return std::nullopt;
  }
  return std::meta::extract<A>(anns[0]);
}

// True iff r carries any annotation whose type is Tag.
template <class Tag>
consteval auto has_tag(std::meta::info refl) -> bool {
  return !std::meta::annotations_of_with_type(refl, ^^Tag).empty();
}

// Compute the program (or subcommand) name: explicit `cli::program` annotation
// if present, otherwise basename(argv0).
template <class T>
auto resolve_program_name(std::string_view argv0) -> std::string {
  if constexpr (constexpr auto pn = get_annotation<program>(^^T); pn) {
    std::string_view name_view = cli::view_of<pn->value>;
    return std::string{name_view};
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

  std::println("");
  std::println("{}", prog);

  if constexpr (constexpr auto ab = detail::get_annotation<about>(^^T); ab) {
    std::println("");
    std::println("{}", cli::view_of<ab->text>);
  }

  std::println("");
  if constexpr (constexpr auto us = detail::get_annotation<usage>(^^T); us) {
    std::println("Usage: {}", cli::view_of<us->text>);
  } else if constexpr (is_variant_v<T>) {
    std::println("Usage: {} <subcommand> [options]", prog);
  } else {
    std::println("Usage: {} [options]", prog);
  }

  if constexpr (is_variant_v<T>) {
    std::println("");
    std::println("Subcommands:");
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

      std::string_view alt_name;
      if constexpr (alt_program) {
        alt_name = cli::view_of<alt_program->value>;
      } else {
        alt_name = std::meta::identifier_of(alt_refl);
      }
      std::string_view alt_text;
      if constexpr (alt_about) {
        alt_text = cli::view_of<alt_about->text>;
      }
      std::println("  {:<20} {}", alt_name, alt_text);
    }
  } else {
    bool any_pos = false;
    template for (constexpr auto memb :
                  std::define_static_array(std::meta::nonstatic_data_members_of(^^T, ctx))) {
      if constexpr (detail::has_tag<positional_tag>(memb) && !detail::has_tag<hidden_tag>(memb)) {
        if (!any_pos) {
          std::println("");
          std::println("Positional arguments:");
          any_pos = true;
        }
        constexpr auto desc_ann = detail::get_annotation<desc>(memb);
        constexpr std::string_view nm = std::meta::identifier_of(memb);
        std::string_view desc_text;
        if constexpr (desc_ann) {
          desc_text = cli::view_of<desc_ann->text>;
        }
        std::println("  {:<20} {}", nm, desc_text);
      }
    }

    std::println("");
    std::println("Options:");
    template for (constexpr auto memb :
                  std::define_static_array(std::meta::nonstatic_data_members_of(^^T, ctx))) {
      if constexpr (!detail::has_tag<positional_tag>(memb) && !detail::has_tag<hidden_tag>(memb)) {
        constexpr auto sn_ann = detail::get_annotation<short_name>(memb);
        constexpr auto ln_ann = detail::get_annotation<long_name>(memb);
        constexpr auto vn_ann = detail::get_annotation<value_name>(memb);
        constexpr auto desc_ann = detail::get_annotation<desc>(memb);

        std::string_view long_str;
        if constexpr (ln_ann) {
          long_str = cli::view_of<ln_ann->name>;
        } else {
          long_str = std::meta::identifier_of(memb);
        }
        char short_ch = sn_ann ? sn_ann->c : std::meta::identifier_of(memb)[0];
        std::string_view value_str;
        if constexpr (vn_ann) {
          value_str = cli::view_of<vn_ann->name>;
        }
        std::string_view desc_text;
        if constexpr (desc_ann) {
          desc_text = cli::view_of<desc_ann->text>;
        }

        std::string label;
        label.reserve(long_str.size() + value_str.size() + 8);
        label += '-';
        label += short_ch;
        label += ", --";
        label += long_str;
        if (!value_str.empty()) {
          label += ' ';
          label += value_str;
        }
        std::println("  {:<28} {}", label, desc_text);
      }
    }
  }

  if constexpr (constexpr auto ep = detail::get_annotation<epilog>(^^T); ep) {
    std::println("");
    std::println("{}", cli::view_of<ep->text>);
  }
  std::println("");
}

} // namespace cli
