# libcli guide

A working knowledge of [P2996 static reflection](https://wg21.link/P2996) is helpful but not required. The library hides most of the reflection machinery behind the `cli::` namespace; this guide walks through the annotation surface, what the parser does with each one, and the two GCC implementation gaps you'll occasionally bump into.

## Mental model

A *libcli program* is a struct (or `std::variant` of structs) describing what arguments the program accepts. Annotations on members and on the struct itself tell the parser how to behave. `cli::parse<T>(argc, argv)` reads `argv` into a fresh `T`, exiting on parse error or on `--help` / `-h`.

```cpp
struct [[=cli::program("greet"), =cli::about("Say hello.")]] Opts {
  [[=cli::desc("Who to greet"), =cli::positional, =cli::required]]
  std::string who;
};
```

Nothing about the parser is registered at runtime — every name, type, default, and validator is read out of the struct at compile time using reflection.

## Architecture: the compile-time parse plan

libcli does not parse `argv` by walking your struct's members at runtime. Instead, `cli::build<T>()` runs at compile time and produces a `program_descriptor` — a flat, reflection-free description of how to parse `T`:

```
build<T>()  ──►  program_descriptor {
                   options:     span<option_descriptor>      // one per flag
                   positionals: span<positional_descriptor>  // one per positional
                   name / version / about / epilog / usage   // program-level strings
                 }
```

Each `option_descriptor` carries the resolved `long_name`, `short_name`, `desc`, `kind` (bool / scalar / vector / counter / help / version), and an `invoke` function pointer. That pointer is the key trick: `cli::build` uses `std::meta::substitute` to instantiate a typed handler (e.g. `invoke_scalar<T, member>`) and `std::meta::extract` to recover it as a plain `bool(*)(void*, std::string_view)`. The member type is baked into the pointer, so the runtime parser can dispatch through it without itself being a template.

The result: `parse_into` and `print_help` are ordinary runtime functions that loop over the descriptor spans — no `template for`, no per-member `if constexpr`. The reflection all happens once, in `build<T>()`, when the plan is constructed. (See [Brevzin's "The Power of `substitute`"](https://brevzin.github.io/c++/2026/03/02/power-of-substitute/) for the underlying technique.)

This is what makes compile-time validation natural: because the plan is a `constexpr` value, a malformed CLI definition (duplicate short name, conflicting annotation) can be rejected with a `static_assert` or a thrown `std::meta::exception` *while building the plan*, before the program ever runs.

## Annotation reference

### Member-level

| Annotation | Effect |
|---|---|
| `cli::desc("...")` | Help text shown next to the option. |
| `cli::short_name('x')` | Use `-x` as the short form. Default: first character of the member name. |
| `cli::long_name("foo")` | Use `--foo` as the long form. Default: the member name. |
| `cli::value_name("PATH")` | Placeholder rendered in help (`--out PATH`). |
| `cli::env("MY_VAR")` | (stubbed) Read the value from an environment variable if not on argv. |
| `cli::positional` | Treat this as a positional argument, not a flag. |
| `cli::required` | Parser exits with an error if not provided. |
| `cli::hidden` | Suppress from `--help` output. |
| `cli::repeatable` | On an integer member, count occurrences (`-vvv` → 3). |
| `cli::help_flag` | Trigger `--help` behaviour (print help, exit 0). |
| `cli::version_flag` | Trigger `--version` behaviour (print program version, exit 0). |
| `cli::range(min, max)` | (stubbed) Reject values outside `[min, max]`. |
| `cli::choices("a", "b", ...)` | (stubbed) Reject values not in the list. |
| `cli::validate_with<&fn>` | (stubbed) Custom validator function. |
| `cli::on_match<&fn>` | (stubbed) Callback fired when the option is parsed. |

### Program-level (attached to the struct itself)

| Annotation | Effect |
|---|---|
| `cli::program("name")` | Program name shown in help and used to match a subcommand. |
| `cli::version("1.0.0")` | Version string printed when a `version_flag` member fires. |
| `cli::about("...")` | Short description shown under the program name in help. |
| `cli::epilog("...")` | Text rendered at the bottom of `--help`. |
| `cli::usage("foo [opts] BAR")` | Override the auto-synthesized `Usage:` line. |

## Member types and parser behaviour

| C++ type | Parsed as |
|---|---|
| `bool` | Presence-only flag. `--name` sets `true`; absence keeps the default. |
| `int`, `long`, `double`, etc. | Single value via `std::stringstream`. With `cli::repeatable`, counts occurrences. |
| `std::string` | Single value (raw, no parsing). |
| `std::vector<T>` | Repeatable option. Each `--name VALUE` appends. As a positional, captures all remaining argv. |
| `std::optional<T>` | Stubbed; will distinguish "absent" from "present with default". |

## Subcommands

Hand a `std::variant<Opts...>` to `cli::parse` and the parser dispatches on `argv[1]`:

```cpp
using Cmd = std::variant<Build, Test, Run>;
auto cmd = cli::parse<Cmd>(argc, argv);
std::visit([](auto& c) { run(c); }, cmd);
```

Each alternative's invocation name comes from its `cli::program("...")` annotation, falling back to the struct's type identifier. Per-subcommand `--help` works automatically: `myapp build --help` prints `Build`'s help, while `myapp --help` lists the subcommands.

## GCC 16.1 caveats

You won't hit these in user code, but they're useful to know if you crack open the headers.

### `extract<T>` rejects pointers to string literals

`std::meta::extract<T>(annotation_info)` throws `reflect_constant failed` when `T` has a `const char*` member that points to a string literal. The literal address has no stable reflectable identity in GCC's current implementation.

The workaround is to promote the bytes to a static-storage `const char[N]` first. `std::define_static_string(sv)` does exactly that and returns the promoted pointer — it's a thin wrapper around `meta::reflect_constant_string + extract<const char*>`. libcli's string-bearing annotations do this in their consteval constructors:

```cpp
struct desc {
  const char* text;
  consteval desc(std::string_view str) noexcept
    : text{std::define_static_string(str)} {}
};
```

After that, reading a `desc` member is just a plain `const char*` access — no `view_of` indirection needed.

### `type_of(annotation_info)` is const-qualified

`std::meta::type_of(annotation_info) == ^^T` never matches a user-written annotation type because GCC returns the type with a top-level `const`. Use `std::meta::remove_cv(type_of(a)) == ^^T`, or call `std::meta::annotations_of_with_type(refl, ^^T)` which handles the comparison internally.

Both issues are GCC implementation gaps relative to the P2996 proposal and will disappear once they're fixed upstream.

## Where to go next

- [examples/](../examples/) — small standalone programs.
- [README feature matrix](../README.md#feature-matrix) — what's wired vs stubbed.
- [CHANGELOG](../CHANGELOG.md) — what landed in each release.
