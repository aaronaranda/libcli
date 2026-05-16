// End-to-end tests for scalar parsing: positional, --long VALUE, -s VALUE,
// --long=VALUE, and default values when absent.

#include <cli/cli.hpp>

#include <gtest/gtest.h>

#include <array>
#include <span>
#include <string>
#include <string_view>

namespace {

struct [[=cli::program("test")]] Opts {
  [[=cli::desc("Input path"), =cli::positional, =cli::required]]
  std::string input;

  [[=cli::desc("Output path"), =cli::short_name('o')]]
  std::string output = "out.txt";

  [[=cli::desc("Worker count"), =cli::short_name('n')]]
  int workers = 1;
};

template <std::size_t N>
auto parse(std::array<std::string_view, N> const &args) -> Opts {
  return cli::parse<Opts>(std::string_view{"test"}, std::span{args.data(), args.size()});
}

} // namespace

TEST(parse_scalar, positional_required) {
  auto opts = parse(std::array<std::string_view, 1>{"my_input.txt"});
  EXPECT_EQ(opts.input, "my_input.txt");
  EXPECT_EQ(opts.output, "out.txt"); // default
  EXPECT_EQ(opts.workers, 1);        // default
}

TEST(parse_scalar, long_form_with_value) {
  auto opts = parse(std::array<std::string_view, 3>{"in.txt", "--output", "result.txt"});
  EXPECT_EQ(opts.output, "result.txt");
}

TEST(parse_scalar, short_form_with_value) {
  auto opts = parse(std::array<std::string_view, 3>{"in.txt", "-o", "result.txt"});
  EXPECT_EQ(opts.output, "result.txt");
}

TEST(parse_scalar, long_form_equals_value) {
  auto opts = parse(std::array<std::string_view, 2>{"in.txt", "--output=result.txt"});
  EXPECT_EQ(opts.output, "result.txt");
}

TEST(parse_scalar, integer_option) {
  auto opts = parse(std::array<std::string_view, 3>{"in.txt", "-n", "8"});
  EXPECT_EQ(opts.workers, 8);
}

TEST(parse_scalar, defaults_preserved_when_absent) {
  auto opts = parse(std::array<std::string_view, 1>{"in.txt"});
  EXPECT_EQ(opts.output, "out.txt");
  EXPECT_EQ(opts.workers, 1);
}
