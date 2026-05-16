#pragma once

#include <array>
#include <cli/annotations.hpp>
#include <cli/concepts.hpp>
#include <cli/error.hpp>
#include <cli/help.hpp>
#include <cli/validators.hpp>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <meta>
#include <print>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace cli::detail {

// Long-form match: --name (with optional --name=value handled by caller).
inline auto matches_long(std::string_view arg, std::string_view name) -> bool {
  if (!arg.starts_with("--")) {
    return false;
  }
  auto rest = arg.substr(2);
  auto eq = rest.find('=');
  if (eq != std::string_view::npos) {
    rest = rest.substr(0, eq);
  }
  return rest == name;
}

// Short-form match: -x (only single-letter form for now).
// TODO: support clustered shorts (-abc), `-x=value`, `-xvalue`.
inline auto matches_short(std::string_view arg, char ch) -> bool {
  return arg.size() == 2 && arg[0] == '-' && arg[1] == ch;
}

// Pull the value bound to an option after a match: --name=value or next argv slot.
// Returns the value plus the number of additional args consumed (0 or 1).
struct value_lookup {
  std::string_view value;
  std::size_t extra_consumed;
  bool found;
};

inline auto extract_value(std::span<const std::string_view> args, std::size_t pos) -> value_lookup {
  auto arg = args[pos];
  if (arg.starts_with("--")) {
    auto eq = arg.find('=');
    if (eq != std::string_view::npos) {
      return {.value = arg.substr(eq + 1), .extra_consumed = 0, .found = true};
    }
  }
  if (pos + 1 < args.size()) {
    return {.value = args[pos + 1], .extra_consumed = 1, .found = true};
  }
  return {.value = {}, .extra_consumed = 0, .found = false};
}

// Parse one stream-readable scalar into `out`.
template <class T>
auto stream_parse(std::string_view text, T &out) -> bool {
  auto iss = std::stringstream{std::string{text}};
  if constexpr (std::is_same_v<T, std::string>) {
    out = std::string{text};
    return true;
  } else {
    iss >> out;
    return !iss.fail();
  }
}

// Skeleton single-struct parser. Many features are stubbed but the dispatch
// shape is in place so we can fill them in incrementally.
template <class Opts>
auto parse_into(Opts &opts, std::string_view argv0, std::span<const std::string_view> args)
  -> void {
  constexpr auto ctx = std::meta::access_context::current();

  // ---- Pre-pass: universal --help / -h short-circuit. ----
  // (A member tagged `cli::help_flag` is the explicit form; this is the
  //  built-in fallback so help works even without an explicit flag.)
  for (auto arg : args) {
    if (arg == "--help" || arg == "-h") {
      cli::print_help<Opts>(argv0);
      std::exit(EXIT_SUCCESS);
    }
  }

  // ---- Collect positional candidates (anything not starting with '-') ----
  std::vector<std::string_view> positionals;
  positionals.reserve(std::size(args));
  for (auto arg : args) {
    if (!arg.starts_with('-') || arg == "-") {
      positionals.push_back(arg);
    }
  }
  std::size_t positional_idx = 0;

  // ---- Per-member loop ----
  template for (constexpr auto memb :
                std::define_static_array(std::meta::nonstatic_data_members_of(^^Opts, ctx))) {
    using T = typename[:std::meta::type_of(memb):];

    constexpr bool is_pos = detail::has_tag<positional_tag>(memb);
    constexpr bool is_required = detail::has_tag<required_tag>(memb);
    constexpr bool is_help = detail::has_tag<help_flag_tag>(memb);
    constexpr bool is_version = detail::has_tag<version_flag_tag>(memb);
    constexpr bool is_repeat = detail::has_tag<repeatable_tag>(memb);

    constexpr auto sn_ann = detail::get_annotation<short_name>(memb);
    constexpr auto ln_ann = detail::get_annotation<long_name>(memb);

    std::string_view long_str;
    if constexpr (ln_ann) {
      long_str = cli::view_of<ln_ann->name>;
    } else {
      long_str = std::meta::identifier_of(memb);
    }
    char short_ch;
    if constexpr (sn_ann) {
      short_ch = sn_ann->c;
    } else {
      short_ch = std::meta::identifier_of(memb)[0];
    }

    if constexpr (is_help) {
      // Explicit help flag — already handled by the pre-pass above.
      continue;
    } else if constexpr (is_version) {
      for (auto arg : args) {
        if (matches_long(arg, long_str) || matches_short(arg, short_ch)) {
          if constexpr (constexpr auto v = detail::get_annotation<version>(^^Opts); v) {
            std::println("{}", cli::view_of<v->value>);
          } else {
            std::println("(no version set)");
          }
          std::exit(EXIT_SUCCESS);
        }
      }
      continue;
    } else if constexpr (is_pos) {
      // Positional. Vector positional captures all remaining; scalar takes one.
      if constexpr (is_vector_v<T>) {
        while (positional_idx < positionals.size()) {
          typename T::value_type tmp{};
          if (!stream_parse(positionals[positional_idx], tmp)) {
            std::cerr << "Failed to parse positional `" << long_str << "` from \""
                      << positionals[positional_idx] << "\"\n";
            std::exit(EXIT_FAILURE);
          }
          opts.[:memb:].push_back(std::move(tmp));
          ++positional_idx;
        }
      } else {
        if (positional_idx < positionals.size()) {
          if (!stream_parse(positionals[positional_idx], opts.[:memb:])) {
            std::cerr << "Failed to parse positional `" << long_str << "` from \""
                      << positionals[positional_idx] << "\"\n";
            std::exit(EXIT_FAILURE);
          }
          ++positional_idx;
        } else if constexpr (is_required) {
          std::cerr << "Missing required positional argument `" << long_str << "`\n";
          cli::print_help<Opts>(argv0);
          std::exit(EXIT_FAILURE);
        }
      }
      continue;
    } else if constexpr (std::is_same_v<T, bool>) {
      // Boolean flag: presence -> true.
      for (auto arg : args) {
        if (matches_long(arg, long_str) || matches_short(arg, short_ch)) {
          opts.[:memb:] = true;
          break;
        }
      }
      continue;
    } else if constexpr (is_repeat && std::is_integral_v<T>) {
      // -vvv style: count occurrences of the short form.
      for (auto arg : args) {
        if (matches_long(arg, long_str)) {
          ++opts.[:memb:];
        } else if (arg.starts_with('-') && !arg.starts_with("--")) {
          for (std::size_t k = 1; k < arg.size(); ++k) {
            if (arg[k] == short_ch)
              ++opts.[:memb:];
          }
        }
      }
      continue;
    } else if constexpr (is_vector_v<T>) {
      // Repeatable value option: --name v1 --name v2.
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (matches_long(args[i], long_str) || matches_short(args[i], short_ch)) {
          auto vl = extract_value(args, i);
          if (!vl.found) {
            std::cerr << "Option " << args[i] << " is missing a value\n";
            std::exit(EXIT_FAILURE);
          }
          typename T::value_type tmp{};
          if (!stream_parse(vl.value, tmp)) {
            std::cerr << "Failed to parse `" << args[i] << "` value \"" << vl.value << "\"\n";
            std::exit(EXIT_FAILURE);
          }
          opts.[:memb:].push_back(std::move(tmp));
          i += vl.extra_consumed;
        }
      }
      continue;
    } else {
      // Generic single-value option.
      bool matched = false;
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (matches_long(args[i], long_str) || matches_short(args[i], short_ch)) {
          auto vl = extract_value(args, i);
          if (!vl.found) {
            std::cerr << "Option " << args[i] << " is missing a value\n";
            std::exit(EXIT_FAILURE);
          }
          if (!stream_parse(vl.value, opts.[:memb:])) {
            std::cerr << "Failed to parse `" << args[i] << "` value \"" << vl.value << "\" as "
                      << std::meta::display_string_of(^^T) << '\n';
            std::exit(EXIT_FAILURE);
          }
          matched = true;
          break;
        }
      }
      if (!matched && is_required) {
        std::cerr << "Missing required option --" << long_str << '\n';
        cli::print_help<Opts>(argv0);
        std::exit(EXIT_FAILURE);
      }

      // TODO: range / choices / validate_with enforcement.
      // TODO: env-var fallback when not matched.
      // TODO: on_match action invocation.
    }
  }

  // TODO: report unknown options not matched by any member.
}

// Subcommand dispatch: pick the variant alternative whose program-name
// matches argv[1], parse the rest into it, emplace into the variant.
template <class Variant>
auto parse_subcommand(std::string_view argv0, std::span<const std::string_view> args) -> Variant {
  // Top-level --help (only when it's the first token) prints the subcommand
  // list. After the subcommand name, --help is forwarded to the matched
  // subcommand's parser so it can print its own per-command help.
  if (!args.empty() && (args[0] == "--help" || args[0] == "-h")) {
    cli::print_help<Variant>(argv0);
    std::exit(EXIT_SUCCESS);
  }

  if (args.empty()) {
    std::cerr << "Missing subcommand. Try --help.\n";
    std::exit(EXIT_FAILURE);
  }

  auto sub_name = args.front();
  auto rest = args.subspan(1);
  Variant result;
  bool matched = false;

  template for (constexpr std::size_t I : [] {
                  std::array<std::size_t, std::variant_size_v<Variant>> arr{};
                  for (std::size_t i = 0; i < arr.size(); ++i)
                    arr[i] = i;
                  return arr;
                }()) {
    using Alt = std::variant_alternative_t<I, Variant>;
    constexpr auto alt_refl = std::meta::dealias(^^Alt);
    constexpr auto pn_ann = detail::get_annotation<program>(alt_refl);
    std::string_view alt_name;
    if constexpr (pn_ann) {
      alt_name = cli::view_of<pn_ann->value>;
    } else {
      alt_name = std::meta::identifier_of(alt_refl);
    }
    if (!matched && sub_name == alt_name) {
      Alt alt{};
      detail::parse_into(alt, argv0, rest);
      result.template emplace<I>(std::move(alt));
      matched = true;
    }
  }

  if (!matched) {
    std::cerr << "Unknown subcommand: " << sub_name << '\n';
    cli::print_help<Variant>(argv0);
    std::exit(EXIT_FAILURE);
  }
  return result;
}

} // namespace cli::detail

namespace cli {

// Public entry: parse args into T (option struct or std::variant of option structs).
template <parseable_root T>
auto parse(std::string_view argv0, std::span<const std::string_view> args) -> T {
  if constexpr (is_variant_v<T>) {
    return detail::parse_subcommand<T>(argv0, args);
  } else {
    T opts{};
    detail::parse_into(opts, argv0, args);
    return opts;
  }
}

template <parseable_root T>
auto parse(int argc, char **argv) -> T {
  std::vector<std::string_view> args;
  args.reserve(static_cast<std::size_t>(argc) - 1);
  for (int i = 1; i < argc; ++i) {
    args.emplace_back(argv[i]);
  }
  return parse<T>(std::string_view{argv[0]}, std::span{args});
}

} // namespace cli
