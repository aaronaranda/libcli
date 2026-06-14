# Changelog

All notable changes to this project are documented here.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Fixed
- Option values are no longer mis-collected as positional arguments.
  `parse_into` now walks argv in a single left-to-right pass with a shared
  cursor, so a flag's value (e.g. the `foo.h` in `--include foo.h target.cpp`)
  can't also be assigned to a positional.
- Unknown options and excess positionals are now reported as errors instead
  of being silently ignored.

### Changed
- Parser rearchitected around a compile-time **parse plan**. `cli::build<T>()`
  produces a `program_descriptor` (flat `option_descriptor` / `positional_descriptor`
  spans) via `std::meta::substitute` + `std::meta::extract`; `parse_into` and
  `print_help` are now ordinary runtime loops over those spans instead of
  `template for` + per-member `if constexpr`. User-facing API is unchanged.
- Annotation value extraction unified behind a single generic
  `detail::get_value<A>` (deduced return type, single-field checked) — replaces
  the per-annotation `get_*` helper functions.
- Annotation internals simplified: string-bearing annotations now hold a plain
  `const char*` (promoted via `std::define_static_string` in a consteval ctor)
  instead of the previous `cstr { std::meta::info }` wrapper. The `view_of<>`
  variable template is no longer needed — consumers read annotations as plain
  `const char*` / `std::string_view`. User-facing syntax (`cli::desc("foo")`)
  is unchanged.

### Removed
- `cli/member_info.hpp` — superseded by the descriptor types built in
  `cli/builder.hpp`.

### Added
- Annotation-driven option struct API: `cli::desc`, `cli::short_name`, `cli::long_name`,
  `cli::value_name`, `cli::env`, `cli::positional`, `cli::required`, `cli::hidden`,
  `cli::repeatable`, `cli::help_flag`, `cli::version_flag`.
- Program-level annotations: `cli::program`, `cli::version`, `cli::about`, `cli::epilog`,
  `cli::usage`.
- `cli::parse<T>(argc, argv)` entry point dispatching on `T`:
  - Option struct: per-member reflection-driven parse.
  - `std::variant<Opts...>`: subcommand dispatch.
- Positional arguments (declaration order), bool flags (presence → true), scalar flags
  with short/long forms and `--name=value`, vector-typed options (multi-value),
  repeatable counter flags (`-vvv`).
- `cli::print_help<T>` with sections for usage, positional, options, subcommands,
  and program-level about/epilog text.
- Auto-routed `--help` / `-h` (top-level prints subcommand list; after the subcommand
  name, forwards to that subcommand's parser).
- `cli::cstr` + `cli::view_of<>` workaround layer that hides two GCC 16.1 reflection
  implementation gaps (see README).

### Stubbed (declared, not yet enforced by the parser)
- `cli::range(min, max)`
- `cli::choices(...)`
- `cli::validate_with<&fn>`
- `cli::on_match<&fn>`
- `cli::env("VAR")` fallback
- `std::optional<T>` member types
- `try_parse<T>` returning `std::expected<T, parse_error>`
- Clustered short flags (`-abc`)

## [0.0.0] - Initial scaffold

- Project setup: CMake build, googletest hookup, Doxygen, clang-format/-tidy configs.

[Unreleased]: https://github.com/aaronaranda/libcli/compare/v0.0.0...HEAD
[0.0.0]: https://github.com/aaronaranda/libcli/releases/tag/v0.0.0
