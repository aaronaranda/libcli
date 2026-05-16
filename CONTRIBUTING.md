# Contributing to libcli

Thanks for your interest. This document covers the practical stuff: building, testing, and submitting a change.

## Reporting issues

Use [GitHub issues](https://github.com/aaronaranda/libcli/issues). For bugs, please include:

- Compiler + version (e.g. `g++ (GCC) 16.1.1`)
- A minimal reproducer that builds against `main`
- What you expected and what you got

## Prerequisites

- **GCC ≥ 16.1** with `-freflection` support. Clang and MSVC don't implement P2996 yet.
- CMake ≥ 4.3
- A POSIX shell (for the convenience scripts; building works on Windows too).

## Build & test

```bash
cmake -S . -B build \
  -DLIBCLI_BUILD_TESTS=ON \
  -DLIBCLI_BUILD_EXAMPLES=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

For coverage:

```bash
cmake -S . -B build -DLIBCLI_BUILD_TESTS=ON -DCODE_COVERAGE=ON
cmake --build build -j --target cli-tests-coverage
```

Open `build/cli-tests-coverage/index.html`.

## Style

Formatting is `.clang-format`; linting is `.clang-tidy`. Run before sending a PR:

```bash
find src tests examples demo.cpp -name '*.hpp' -o -name '*.cpp' | xargs clang-format -i
```

If a clang-tidy check is noisy for a legitimate reason, prefer adjusting the config to suppressing inline.

## Adding a feature

1. Open an issue first if it's non-trivial — saves rework.
2. Land the test in `tests/` alongside the implementation. New parser behaviour without a test will be sent back.
3. Update the feature matrix in [README.md](README.md) and add a `CHANGELOG.md` entry under `[Unreleased]`.
4. If the change affects the public API surface, add or update an example under `examples/`.

## Commit messages

Conventional-commits style is appreciated but not required. Subject in imperative mood under 72 chars; body explaining *why*.

```
Subject line under 72 chars

Longer explanation if the change isn't obvious from the diff.
Reference issues as `#123`.
```

## PR checklist

- [ ] Tests pass (`ctest --test-dir build`)
- [ ] Format check passes (`clang-format --dry-run -Werror …`)
- [ ] Updated `CHANGELOG.md` under `[Unreleased]`
- [ ] Updated `README.md` feature matrix if behaviour changed
- [ ] Added/updated examples for user-visible features

## Project layout

```
src/cli/        # the header-only library (one feature per .hpp)
tests/          # gtest unit + integration tests
examples/       # small standalone programs
docs/           # narrative + Doxyfile
cmake/          # find-module helpers + install scaffolding
.github/        # CI workflows + templates
```
