// Subcommand dispatch via std::variant: the right alternative is selected and
// populated, defaults for other alternatives are untouched.

#include <cli/cli.hpp>

#include <gtest/gtest.h>

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace {

struct [[=cli::program("build")]] Build {
  [[=cli::desc("Target"), =cli::positional, =cli::required]]
  std::string target;

  [[=cli::desc("Release"), =cli::short_name('r')]]
  bool release = false;
};

struct [[=cli::program("test")]] TestCmd {
  [[=cli::desc("Filter"), =cli::short_name('f')]]
  std::string filter;
};

using Command = std::variant<Build, TestCmd>;

template <std::size_t N>
auto parse(std::array<std::string_view, N> const &args) -> Command {
  return cli::parse<Command>(std::string_view{"test"}, std::span{args.data(), args.size()});
}

} // namespace

TEST(subcommand, dispatches_build) {
  auto cmd = parse(std::array<std::string_view, 3>{"build", "mytarget", "--release"});
  ASSERT_TRUE(std::holds_alternative<Build>(cmd));
  auto const &b = std::get<Build>(cmd);
  EXPECT_EQ(b.target, "mytarget");
  EXPECT_TRUE(b.release);
}

TEST(subcommand, dispatches_test) {
  auto cmd = parse(std::array<std::string_view, 3>{"test", "-f", "smoke"});
  ASSERT_TRUE(std::holds_alternative<TestCmd>(cmd));
  auto const &got = std::get<TestCmd>(cmd);
  EXPECT_EQ(got.filter, "smoke");
}

TEST(subcommand, build_defaults_when_only_positional) {
  auto cmd = parse(std::array<std::string_view, 2>{"build", "mytarget"});
  ASSERT_TRUE(std::holds_alternative<Build>(cmd));
  EXPECT_EQ(std::get<Build>(cmd).target, "mytarget");
  EXPECT_FALSE(std::get<Build>(cmd).release);
}
