# libcli

[![CI](https://github.com/aaronaranda/libcli/actions/workflows/ci.yml/badge.svg)](https://github.com/aaronaranda/libcli/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![C++ Standard](https://img.shields.io/badge/c%2B%2B-26-blue.svg)](https://en.cppreference.com/w/cpp/26)
[![Header only](https://img.shields.io/badge/header--only-yes-brightgreen.svg)](#install)

A header-only C++26 command-line argument parser driven entirely by **static reflection**. Describe your options as a plain struct, attach behaviour with annotations, and `cli::parse` does the rest — no macros, no builder boilerplate, no runtime registration.

```cpp
#include <cli/cli.hpp>
#include <print>

struct [[=cli::program("greet"),
         =cli::version("0.1.0"),
         =cli::about("Say hello to someone.")]]
Opts {
  [[=cli::desc("Who to greet"), =cli::positional, =cli::required]]
  std::string who;

  [[=cli::desc("Greeting volume (0-11)"),
    =cli::short_name('v'),
    =cli::value_name("N"),
    =cli::range(0, 11)]]
  int volume = 5;

  [[=cli::desc("Use SHOUTING"), =cli::short_name('s')]]
  bool shout = false;
};

int main(int argc, char** argv) {
  auto opts = cli::parse<Opts>(argc, argv);
  auto msg = std::format("Hello, {}!", opts.who);
  if (opts.shout) std::transform(msg.begin(), msg.end(), msg.begin(), ::toupper);
  std::println("{}", msg);
}
```

```text
$ greet --help

greet

Say hello to someone.

Usage: greet [options]

Positional arguments:
  who                  Who to greet

Options:
  -v, --volume N               Greeting volume (0-11)
  -s, --shout                  Use SHOUTING
```

## Why libcli?

| | libcli | [CLI11] | [argparse] | [cxxopts] |
|---|---|---|---|---|
| Options struct is the source of truth | ✅ | ❌ (builder API) | ❌ (builder API) | ❌ (builder API) |
| Zero macros | ✅ | ✅ | ✅ | ✅ |
| No runtime registration step | ✅ | ❌ | ❌ | ❌ |
| Subcommands via `std::variant` | ✅ | ❌ (subparser API) | ❌ | ❌ |
| Help and parse table generated at compile time | ✅ | ❌ | ❌ | ❌ |
| Standard required | C++26 | C++11 | C++17 | C++11 |

The trade-off is at the bottom row: libcli needs a compiler with **P2996 static reflection**, which today means **GCC 16.1 or newer**. In exchange, every option name, type, default, and validator is derived from your struct at compile time, so there is no schema/code drift to keep in sync.

[CLI11]: https://github.com/CLIUtils/CLI11
[argparse]: https://github.com/p-ranav/argparse
[cxxopts]: https://github.com/jarro2783/cxxopts

## Status

Pre-release (`0.0.x`). The annotation surface is stable; the parser implementation is still filling in features tagged `// TODO` (see the [CHANGELOG](CHANGELOG.md) for what's wired and what's stubbed). Feedback and PRs welcome.

## Install

### FetchContent (recommended)

```cmake
include(FetchContent)
FetchContent_Declare(
  libcli
  GIT_REPOSITORY https://github.com/aaronaranda/libcli.git
  GIT_TAG main)
FetchContent_MakeAvailable(libcli)

target_link_libraries(my_app PRIVATE libcli::cli)
```

### find_package (after `cmake --install`)

```cmake
find_package(libcli 0.1 REQUIRED)
target_link_libraries(my_app PRIVATE libcli::cli)
```

Build options:

| Option | Default | Effect |
|---|---|---|
| `LIBCLI_BUILD_TESTS` | OFF | Build googletest-based test suite. |
| `LIBCLI_BUILD_EXAMPLES` | OFF | Build the example programs under `examples/`. |
| `LIBCLI_BUILD_DOCS` | OFF | Generate Doxygen HTML into `build/docs/html/`. |
| `LIBCLI_BUILD_BENCHMARKS` | OFF | Build benchmark suite (currently empty). |

## Requirements

- A C++26 compiler with static reflection support (`-freflection`):
  - **GCC ≥ 16.1** — known good.
  - Clang/MSVC do not yet implement P2996.
- CMake ≥ 4.3.

## Feature matrix

| Feature | Status |
|---|---|
| Positional arguments | ✅ |
| Required vs optional members | ✅ |
| Short (`-v`) and long (`--volume`) flags | ✅ |
| Boolean flags (presence → `true`) | ✅ |
| Repeatable counter flags (`-vvv`) | ✅ |
| Vector-typed options (multi-value) | ✅ |
| `--name=value` form | ✅ |
| Subcommands via `std::variant<...>` | ✅ |
| `--help` / `-h` auto-routing per subcommand | ✅ |
| Program-level `program`/`version`/`about`/`epilog`/`usage` annotations | ✅ |
| `cli::range(min, max)` validator | ⏳ stubbed, not enforced |
| `cli::choices(...)` validator | ⏳ stubbed, not enforced |
| `cli::validate_with<&fn>` | ⏳ stubbed |
| `cli::on_match<&fn>` action callbacks | ⏳ stubbed |
| `cli::env("VAR")` env-var fallback | ⏳ stubbed |
| Clustered shorts (`-abc` = `-a -b -c`) | ⏳ |
| `std::optional<T>` member type | ⏳ |
| `try_parse<T>` returning `std::expected` | ⏳ |

See [CHANGELOG.md](CHANGELOG.md) for what landed in each release.

## GCC reflection caveats

A few rough edges in GCC 16.1's reflection implementation that libcli handles internally; documenting them here so contributors don't relearn the lesson:

1. **`extract<T>` rejects `const char*` to a string literal.** `std::meta::extract<T>(ann)` throws `reflect_constant failed` when `T` has a `const char*` member that points to a raw string literal (no stable identity). libcli's string-bearing annotations route the pointer through `std::define_static_string` in their consteval ctors — that promotes the bytes to a static-storage `const char[N]` with reflectable identity, after which `extract` round-trips cleanly.
2. **`std::meta::type_of(annotation_info)` returns the type with a top-level `const`.** Direct equality comparisons against `^^T` therefore never match. libcli uses `annotations_of_with_type(refl, ^^T)` which handles the cv stripping internally; if you reach for `type_of(a) == ^^T` yourself, wrap with `remove_cv` first.

Both are tracked at [GCC bugzilla](https://gcc.gnu.org/bugzilla/) — replace with concrete bug links once filed.

## Documentation

- [Guide](docs/guide.md) — narrative walk through the annotation surface.
- [Examples](examples/) — small programs covering positional, flags, subcommands, etc.
- Doxygen HTML — enable `-DLIBCLI_BUILD_DOCS=ON` and build the `docs` target.

## Contributing

PRs and issues welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for build/test instructions and style notes.

## License

[MIT](LICENSE).
