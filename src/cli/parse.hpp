#pragma once

#include <array>
#include <cli/annotations.hpp>
#include <cli/builder.hpp>
#include <cli/concepts.hpp>
#include <cli/descriptors.hpp>
#include <cli/detail.hpp>
#include <cli/error.hpp>
#include <cli/help.hpp>
#include <cli/member_info.hpp>
#include <cli/validators.hpp>
#include <cstddef>
#include <cstdlib>
#include <meta>
#include <print>
#include <ranges>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace cli::detail {

// match options in long form --name=value or --name value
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

// match options in short form like -k or -k v
// TODO: support clustered shorts (-abc), `-x=value`, `-xvalue`.
inline auto matches_short(std::string_view arg, char ch) -> bool {
  return std::size(arg) == 2 && arg[0] == '-' && arg[1] == ch;
}

// value bound to option after match or next arg
// also includes the number of extra args consumed (0 or 1)
struct value_lookup {
  std::string_view value;
  std::size_t extra_consumed;
  bool found;
};

// extract value from arg
inline auto extract_value(std::span<const std::string_view> args, std::size_t pos) -> value_lookup {
  auto arg = args[pos];
  if (arg.starts_with("--")) {
    auto eq = arg.find('=');
    if (eq != std::string_view::npos) {
      return {.value = arg.substr(eq + 1), .extra_consumed = 0, .found = true};
    }
  }
  if (pos + 1 < std::size(args)) {
    return {.value = args[pos + 1], .extra_consumed = 1, .found = true};
  }
  return {.value = {}, .extra_consumed = 0, .found = false};
}

// single struct parser
template <class Opts>
auto parse_into(Opts &opts, std::string_view argv0, std::span<const std::string_view> args)
  -> void {
  constexpr auto ctx = std::meta::access_context::current();

  for (auto arg : args) {
    if (arg == "--help" || arg == "-h") {
      cli::print_help<Opts>(argv0);
      std::exit(EXIT_SUCCESS);
    }
  }

  // collect anything that doesn't start with a '-'
  std::vector<std::string_view> positionals{};
  positionals.reserve(std::size(args));
  for (auto arg : args) {
    if (!arg.starts_with('-') || arg == "-") {
      positionals.push_back(arg);
    }
  }

  std::size_t positional_idx{0};
  static constexpr auto members =
    std::define_static_array(std::meta::nonstatic_data_members_of(^^Opts, ctx));

  // switch over option_kind for matching and use the descriptor's invoke for parsing
  static constexpr auto plan = cli::build<Opts>();
  for (const auto &opt : plan.options) {
    switch (opt.kind) {
      case option_kind::help:
        {
          for (auto arg : args) {
            if (matches_long(arg, opt.long_name) || matches_short(arg, opt.short_name)) {
              cli::print_help<Opts>(argv0);
              std::exit(EXIT_SUCCESS);
            }
          }
          break;
        }
      case option_kind::version:
        {
          for (auto arg : args) {
            if (matches_long(arg, opt.long_name) || matches_short(arg, opt.short_name)) {
              std::println("{}", plan.version != nullptr ? plan.version : "(no version set)");
              std::exit(EXIT_SUCCESS);
            }
          }
          break;
        }
      case option_kind::bool_flag:
        {
          for (auto arg : args) {
            if (matches_long(arg, opt.long_name) || matches_short(arg, opt.short_name)) {
              opt.invoke(&opts, "");
              break;
            }
          }
          break;
        }
      case option_kind::counter:
        {
          for (auto arg : args) {
            if (matches_long(arg, opt.long_name)) {
              opt.invoke(&opts, "");
            } else if (arg.starts_with('-') && !arg.starts_with("--")) {
              for (std::size_t k = 1; k < std::size(arg); ++k) {
                if (arg[k] == opt.short_name) {
                  opt.invoke(&opts, "");
                }
              }
            }
          }
          break;
        }
      case option_kind::scalar:
        {
          bool matched{false};
          for (std::size_t i = 0; i < std::size(args); ++i) {
            if (matches_long(args[i], opt.long_name) || matches_short(args[i], opt.short_name)) {
              auto vl = extract_value(args, i);
              if (!vl.found) {
                std::println(stderr, "Option {} is missing a value", args[i]);
                std::exit(EXIT_FAILURE);
              }
              if (!opt.invoke(&opts, vl.value)) {
                std::println(stderr, "Failed to parse `{}` value \"{}\"", args[i], vl.value);
                std::exit(EXIT_FAILURE);
              }
              matched = true;
              break;
            }
          }
          if (!matched && opt.is_required) {
            std::println(stderr, "Missing required option --{}", opt.long_name);
            cli::print_help<Opts>(argv0);
            std::exit(EXIT_FAILURE);
          }
          break;
        }
      case option_kind::vector:
        {
          for (std::size_t i = 0; i < std::size(args); ++i) {
            if (matches_long(args[i], opt.long_name) || matches_short(args[i], opt.short_name)) {
              auto vl = extract_value(args, i);
              if (!vl.found) {
                std::println(stderr, "Option {} is missing a value", args[i]);
                std::exit(EXIT_FAILURE);
              }
              if (!opt.invoke(&opts, vl.value)) {
                std::println(stderr, "Failed to parse `{}` value \"{}\"", args[i], vl.value);
                std::exit(EXIT_FAILURE);
              }
              i += vl.extra_consumed;
            }
          }
          break;
        }
    }
  }

  // Per-member loop now only handles positional arguments; the remaining
  // template-for + if constexpr branch goes away in commit 5 when positionals
  // also migrate to the plan.
  template for (constexpr auto memb : members) {
    using T = typename[:std::meta::type_of(memb):];
    constexpr cli::member_info mi{memb};

    if constexpr (mi.is_positional) {
      if constexpr (is_vector<T>) {
        while (positional_idx < std::size(positionals)) {
          typename T::value_type tmp{};
          if (!stream_parse(positionals[positional_idx], tmp)) {
            std::println(
              stderr,
              "Failed to parse positional `{}` from \"{}\"",
              mi.long_name,
              positionals[positional_idx]);
            std::exit(EXIT_FAILURE);
          }
          opts.[:memb:].push_back(std::move(tmp));
          ++positional_idx;
        }
      } else {
        if (positional_idx < std::size(positionals)) {
          if (!stream_parse(positionals[positional_idx], opts.[:memb:])) {
            std::println(
              stderr,
              "Failed to parse positional `{}` from \"{}\"",
              mi.long_name,
              positionals[positional_idx]);
            std::exit(EXIT_FAILURE);
          }
          ++positional_idx;
        } else if constexpr (mi.is_required) {
          std::println(stderr, "Missing required positional argument `{}`", mi.long_name);
          cli::print_help<Opts>(argv0);
          std::exit(EXIT_FAILURE);
        }
      }
    }

    // TODO: range / choices / validate_with enforcement.
    // TODO: env-var fallback when not matched.
    // TODO: on_match action invocation.
  }

  // TODO: report unknown options not matched by any member.
}

// handle subcommand
// pick the variant alt whose program name matches argv[1]
template <class Variant>
auto parse_subcommand(std::string_view argv0, std::span<const std::string_view> args) -> Variant {
  // top-level --help (only when it's the first arg) prints the subcommand
  // list. After the subcommand name, --help is forwarded to the matched
  // subcommand's parser so it can print its own help.
  if (!std::empty(args) && (args[0] == "--help" || args[0] == "-h")) {
    cli::print_help<Variant>(argv0);
    std::exit(EXIT_SUCCESS);
  }

  if (std::empty(args)) {
    std::println(stderr, "Missing subcommand. Try --help.");
    std::exit(EXIT_FAILURE);
  }

  auto sub_name = args.front();
  auto rest = args.subspan(1);
  Variant result;
  bool matched = false;

  template for (constexpr std::size_t I :
                std::views::iota(0uz, std::meta::variant_size(^^Variant))) {
    constexpr auto Alt = std::meta::variant_alternative(I, ^^Variant);
    constexpr auto alt_refl = std::meta::dealias(Alt);
    constexpr auto pn_ann = detail::get_annotation<program>(alt_refl);

    std::string_view alt_name =
      pn_ann ? std::string_view{pn_ann->value} : std::meta::identifier_of(alt_refl);
    if (!matched && sub_name == alt_name) {
      typename[:Alt:] alt{};
      detail::parse_into(alt, argv0, rest);
      result.template emplace<I>(std::move(alt));
      matched = true;
    }
  }

  if (!matched) {
    std::println(stderr, "Unknown subcommand: {}", sub_name);
    cli::print_help<Variant>(argv0);
    std::exit(EXIT_FAILURE);
  }
  return result;
}

} // namespace cli::detail

namespace cli {

/**
 * @brief Entry point to parse args into T
 *
 * @tparam T
 * @param argv0 Exec path
 * @param args
 * @returns T parsed from cli
 */
template <parseable_root T>
auto parse(std::string_view argv0, std::span<const std::string_view> args) -> T {
  if constexpr (is_variant<T>) {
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
