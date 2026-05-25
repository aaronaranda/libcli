// Tests for bool flags, repeatable counters, and vector-typed options.

#include <array>
#include <cli/cli.hpp>
#include <gtest/gtest.h>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct[[= cli::program("test")]] Opts {
  [[ = cli::desc("Verbose mode"), = cli::short_name('v') ]] bool verbose = false;

  [[ = cli::desc("Dry-run"), = cli::short_name('d') ]] bool dry_run = false;

  [[ = cli::desc("Include directory"),
     = cli::short_name('I'),
     = cli::long_name("include") ]] std::vector<std::string>
    includes;

  [[
    = cli::desc("Verbosity counter"),
    = cli::short_name('q'),
    = cli::long_name("quiet"),
    = cli::repeatable
  ]] int quiet_level = 0;
};

template <std::size_t N>
auto parse(const std::array<std::string_view, N> &args) -> Opts {
  return cli::parse<Opts>(std::string_view{"test"}, std::span{args.data(), args.size()});
}

} // namespace

TEST(parse_flags, bool_flag_short) {
  auto opts = parse(std::array<std::string_view, 1>{"-v"});
  EXPECT_TRUE(opts.verbose);
  EXPECT_FALSE(opts.dry_run);
}

TEST(parse_flags, bool_flag_long) {
  auto opts = parse(std::array<std::string_view, 1>{"--verbose"});
  EXPECT_TRUE(opts.verbose);
}

TEST(parse_flags, bool_flag_absent_keeps_default) {
  auto opts = parse(std::array<std::string_view, 0>{});
  EXPECT_FALSE(opts.verbose);
  EXPECT_FALSE(opts.dry_run);
}

TEST(parse_flags, vector_option_accumulates) {
  auto opts = parse(std::array<std::string_view, 4>{"--include", "foo.h", "-I", "bar.h"});
  ASSERT_EQ(opts.includes.size(), 2u);
  EXPECT_EQ(opts.includes[0], "foo.h");
  EXPECT_EQ(opts.includes[1], "bar.h");
}

TEST(parse_flags, repeatable_long_form_increments) {
  auto opts = parse(std::array<std::string_view, 3>{"--quiet", "--quiet", "--quiet"});
  EXPECT_EQ(opts.quiet_level, 3);
}
