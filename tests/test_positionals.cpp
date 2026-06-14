// Regression tests for argument consumption: a flag's value must never be
// mis-collected as a positional (B1), and positionals interleaved with flags
// must still land in the right members.

#include <cli/cli.hpp>
#include <gtest/gtest.h>

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct [[=cli::program("test")]] Opts {
  [[=cli::desc("Source file"), =cli::positional, =cli::required]]
  std::string source;

  [[=cli::desc("Include dirs"), =cli::short_name('I'), =cli::long_name("include")]]
  std::vector<std::string> includes;

  [[=cli::desc("Port"), =cli::short_name('p')]]
  int port = 0;

  [[=cli::desc("Verbose"), =cli::short_name('v')]]
  bool verbose = false;
};

template <std::size_t N>
auto parse(std::array<std::string_view, N> const &args) -> Opts {
  return cli::parse<Opts>(std::string_view{"test"}, std::span{args.data(), args.size()});
}

} // namespace

// The core B1 bug: `--include foo.h target.cpp` must put target.cpp in the
// positional and foo.h in the vector option — not foo.h in both.
TEST(positionals, flag_value_not_collected_as_positional) {
  auto opts = parse(std::array<std::string_view, 3>{"--include", "foo.h", "target.cpp"});
  EXPECT_EQ(opts.source, "target.cpp");
  ASSERT_EQ(opts.includes.size(), 1u);
  EXPECT_EQ(opts.includes[0], "foo.h");
}

// Scalar flag value (a number) must not be grabbed as the positional.
TEST(positionals, scalar_value_not_collected_as_positional) {
  auto opts = parse(std::array<std::string_view, 3>{"--port", "9090", "main.cpp"});
  EXPECT_EQ(opts.source, "main.cpp");
  EXPECT_EQ(opts.port, 9090);
}

// Positional before the flag.
TEST(positionals, positional_before_flag) {
  auto opts = parse(std::array<std::string_view, 3>{"main.cpp", "--port", "9090"});
  EXPECT_EQ(opts.source, "main.cpp");
  EXPECT_EQ(opts.port, 9090);
}

// Bool flag interleaved with positional — bool consumes no value.
TEST(positionals, bool_flag_does_not_eat_positional) {
  auto opts = parse(std::array<std::string_view, 2>{"--verbose", "main.cpp"});
  EXPECT_TRUE(opts.verbose);
  EXPECT_EQ(opts.source, "main.cpp");
}

// --name=value form leaves the following token as the positional.
TEST(positionals, equals_form_leaves_positional) {
  auto opts = parse(std::array<std::string_view, 2>{"--port=9090", "main.cpp"});
  EXPECT_EQ(opts.port, 9090);
  EXPECT_EQ(opts.source, "main.cpp");
}

// Multiple repeated vector flags plus a trailing positional.
TEST(positionals, repeated_vector_flag_then_positional) {
  auto opts =
    parse(std::array<std::string_view, 5>{"-I", "a", "--include", "b", "main.cpp"});
  EXPECT_EQ(opts.source, "main.cpp");
  ASSERT_EQ(opts.includes.size(), 2u);
  EXPECT_EQ(opts.includes[0], "a");
  EXPECT_EQ(opts.includes[1], "b");
}
