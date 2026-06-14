#pragma once

#include <cli/annotations.hpp>
#include <cli/builder.hpp>
#include <cli/concepts.hpp>
#include <cli/descriptors.hpp>
#include <cli/detail.hpp>
#include <cli/error.hpp>
#include <cli/help.hpp>
#include <cli/validators.hpp>
#include <cstddef>
#include <cstdlib>
#include <meta>
#include <print>
#include <span>
#include <string>
#include <string_view>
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

// Find the option descriptor matching an option token, or nullptr.
// Handles long (`--name`, `--name=v`), short (`-x`), and clustered counter
// short forms (`-vvv`). Clustered different shorts (`-abc`) are not yet
// supported (see P2).
inline auto match_option(std::span<const option_descriptor> options, std::string_view arg)
  -> const option_descriptor * {
  for (const auto &opt : options) {
    if (matches_long(arg, opt.long_name) || matches_short(arg, opt.short_name)) {
      return &opt;
    }
  }
  // clustered counter short form
  if (std::size(arg) > 2 && arg[0] == '-' && arg[1] != '-') {
    for (const auto &opt : options) {
      if (opt.kind != option_kind::counter || opt.short_name != arg[1]) {
        continue;
      }
      bool all_same = true;
      for (std::size_t k = 1; k < std::size(arg); ++k) {
        if (arg[k] != opt.short_name) {
          all_same = false;
          break;
        }
      }
      if (all_same) {
        return &opt;
      }
    }
  }
  return nullptr;
}

// single struct parser
template <class Opts>
auto parse_into(Opts &opts, std::string_view argv0, std::span<const std::string_view> args)
  -> void {
  static constexpr auto plan = cli::build<Opts>();

  // Built-in --help / -h wins from any position, regardless of other errors.
  for (auto arg : args) {
    if (arg == "--help" || arg == "-h") {
      cli::print_help<Opts>(argv0);
      std::exit(EXIT_SUCCESS);
    }
  }

  // classify tokens from left to right as an option, positional, or unknown.
  std::vector<bool> option_seen(std::size(plan.options), false);
  std::vector<bool> positional_filled(std::size(plan.positionals), false);
  std::size_t positional_idx{0};

  for (std::size_t i = 0; i < std::size(args); ++i) {
    auto arg = args[i];
    bool is_option = arg.starts_with('-') && arg != "-";

    if (is_option) {
      const option_descriptor *opt = match_option(plan.options, arg);
      if (opt == nullptr) {
        std::println(stderr, "Unknown option {}", arg);
        cli::print_help<Opts>(argv0);
        std::exit(EXIT_FAILURE);
      }
      option_seen[static_cast<std::size_t>(opt - std::data(plan.options))] = true;

      switch (opt->kind) {
        case option_kind::help:
          cli::print_help<Opts>(argv0);
          std::exit(EXIT_SUCCESS);
        case option_kind::version:
          std::println("{}", plan.version != nullptr ? plan.version : "(no version set)");
          std::exit(EXIT_SUCCESS);
        case option_kind::bool_flag:
          opt->invoke(&opts, "");
          break;
        case option_kind::counter:
          {
            std::size_t times = matches_long(arg, opt->long_name) ? 1 : (std::size(arg) - 1);
            for (std::size_t t = 0; t < times; ++t) {
              opt->invoke(&opts, "");
            }
            break;
          }
        case option_kind::scalar:
        case option_kind::vector:
          {
            auto vl = extract_value(args, i);
            if (!vl.found) {
              std::println(stderr, "Option {} is missing a value", arg);
              std::exit(EXIT_FAILURE);
            }
            if (!opt->invoke(&opts, vl.value)) {
              std::println(stderr, "Failed to parse `{}` value \"{}\"", arg, vl.value);
              std::exit(EXIT_FAILURE);
            }
            i += vl.extra_consumed;
            break;
          }
      }
    } else {
      // handle positional tokens
      if (positional_idx >= std::size(plan.positionals)) {
        std::println(stderr, "Unexpected argument \"{}\"", arg);
        cli::print_help<Opts>(argv0);
        std::exit(EXIT_FAILURE);
      }
      const auto &pos = plan.positionals[positional_idx];
      if (!pos.invoke(&opts, arg)) {
        std::println(stderr, "Failed to parse positional `{}` from \"{}\"", pos.name, arg);
        std::exit(EXIT_FAILURE);
      }
      positional_filled[positional_idx] = true;
      if (!pos.is_vector) {
        ++positional_idx;
      }
    }
  }

  // required options/positionals
  for (std::size_t o = 0; o < std::size(plan.options); ++o) {
    if (plan.options[o].is_required && !option_seen[o]) {
      std::println(stderr, "Missing required option --{}", plan.options[o].long_name);
      cli::print_help<Opts>(argv0);
      std::exit(EXIT_FAILURE);
    }
  }
  for (std::size_t p = 0; p < std::size(plan.positionals); ++p) {
    if (plan.positionals[p].is_required && !positional_filled[p]) {
      std::println(stderr, "Missing required positional argument `{}`", plan.positionals[p].name);
      cli::print_help<Opts>(argv0);
      std::exit(EXIT_FAILURE);
    }
  }

  // TODO: range / choices / validate_with enforcement.
  // TODO: env-var fallback when not matched.
  // TODO: on_match action invocation.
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
