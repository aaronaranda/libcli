// 04_subcommands.cpp — subcommand dispatch via std::variant.
//
//   $ 04_subcommands --help
//   $ 04_subcommands build mytarget --release
//   $ 04_subcommands test --filter smoke

#include <cli/cli.hpp>

#include <print>
#include <string>
#include <type_traits>
#include <variant>

struct [[=cli::program("build"),
         =cli::about("Compile a target.")]]
Build {
  [[=cli::desc("Build target name"),
    =cli::positional,
    =cli::required]]
  std::string target;

  [[=cli::desc("Optimize for release"),
    =cli::short_name('r')]]
  bool release = false;
};

struct [[=cli::program("test"),
         =cli::about("Run the test suite.")]]
Test {
  [[=cli::desc("Filter tests by substring"),
    =cli::short_name('f')]]
  std::string filter;
};

using Command = std::variant<Build, Test>;

int main(int argc, char **argv) {
  auto cmd = cli::parse<Command>(argc, argv);
  std::visit(
    [](auto &c) {
      using T = std::remove_cvref_t<decltype(c)>;
      if constexpr (std::is_same_v<T, Build>) {
        std::println("build target={} release={}", c.target, c.release);
      } else if constexpr (std::is_same_v<T, Test>) {
        std::println("test filter={}", c.filter);
      }
    },
    cmd);
  return 0;
}
