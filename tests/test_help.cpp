// Smoke tests: print_help runs to completion without throwing or aborting for
// the common shapes (plain struct, struct with positional, std::variant).

#include <cli/cli.hpp>

#include <gtest/gtest.h>

#include <cstdio>
#include <string>
#include <variant>

namespace {

// Redirect stdout to /dev/null for the duration of a block. We only care that
// print_help completes; the formatted text itself is exercised by golden
// snapshot tests once those are added.
struct stdout_silencer {
  std::FILE *saved_stdout;
  stdout_silencer()
    : saved_stdout{stdout} {
    std::freopen("/dev/null", "w", stdout);
  }
  ~stdout_silencer() {
    std::freopen("/dev/tty", "w", stdout);
  }
  stdout_silencer(stdout_silencer const &) = delete;
  stdout_silencer &operator=(stdout_silencer const &) = delete;
};

struct [[=cli::program("plain"), =cli::about("Plain struct.")]] Plain {
  [[=cli::desc("Input"), =cli::positional, =cli::required]]
  std::string input;

  [[=cli::desc("Verbose"), =cli::short_name('v')]]
  bool verbose = false;
};

struct [[=cli::program("foo")]] Foo {
  [[=cli::desc("Target"), =cli::positional, =cli::required]]
  std::string target;
};

struct [[=cli::program("bar")]] Bar {
  [[=cli::desc("Filter")]]
  std::string filter;
};

using Command = std::variant<Foo, Bar>;

} // namespace

TEST(help, plain_struct_does_not_crash) {
  stdout_silencer silencer;
  EXPECT_NO_THROW(cli::print_help<Plain>("plain"));
}

TEST(help, variant_subcommand_list_does_not_crash) {
  stdout_silencer silencer;
  EXPECT_NO_THROW(cli::print_help<Command>("cmd"));
}

TEST(help, per_subcommand_help_does_not_crash) {
  stdout_silencer silencer;
  EXPECT_NO_THROW(cli::print_help<Foo>("cmd"));
  EXPECT_NO_THROW(cli::print_help<Bar>("cmd"));
}
