// 05_advanced.cpp — repeatable counter, vector option, explicit help/version flags,
// program-level version annotation.
//
//   $ 05_advanced --version
//   $ 05_advanced -vvv --include foo.h --include bar.h target.cpp

#include <cli/cli.hpp>

#include <print>
#include <string>
#include <vector>

struct [[=cli::program("ingest"),
         =cli::version("0.1.0"),
         =cli::about("Process source files with adjustable verbosity."),
         =cli::epilog("See `ingest --help` for full details.")]]
Opts {
  [[=cli::desc("Input file"), =cli::positional, =cli::required]]
  std::string source;

  [[=cli::desc("Additional include directory (repeatable)"),
    =cli::short_name('I'),
    =cli::long_name("include"),
    =cli::value_name("DIR")]]
  std::vector<std::string> includes;

  [[=cli::desc("Increase verbosity (repeat: -vv, -vvv)"),
    =cli::short_name('v'),
    =cli::repeatable]]
  int verbosity = 0;

  [[=cli::desc("Print version and exit"),
    =cli::short_name('V'),
    =cli::version_flag]]
  bool show_version = false;

  [[=cli::desc("Print help and exit"),
    =cli::short_name('h'),
    =cli::help_flag]]
  bool show_help = false;
};

int main(int argc, char **argv) {
  auto opts = cli::parse<Opts>(argc, argv);
  std::println("ingest source={} verbosity={}", opts.source, opts.verbosity);
  for (auto const &inc : opts.includes) {
    std::println("  include {}", inc);
  }
  return 0;
}
