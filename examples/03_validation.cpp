// 03_validation.cpp — range and choices annotations.
//
// NOTE: validators are declared but not yet enforced by the parser (see README
// status table). This file demonstrates the intended syntax; once validation
// lands, this program will reject `--jobs 999` and `--format invalid` instead
// of accepting them.

#include <cli/cli.hpp>

#include <print>
#include <string>

struct [[=cli::program("build"),
         =cli::about("Demonstrates range and choices validators.")]]
Opts {
  [[=cli::desc("Build target"), =cli::positional, =cli::required]]
  std::string target;

  [[=cli::desc("Parallel jobs (1-64)"),
    =cli::short_name('j'),
    =cli::value_name("N"),
    =cli::range(1, 64)]]
  int jobs = 1;

  [[=cli::desc("Output format"),
    =cli::short_name('f'),
    =cli::choices("pretty", "json", "junit")]]
  std::string format = "pretty";
};

int main(int argc, char **argv) {
  auto opts = cli::parse<Opts>(argc, argv);
  std::println("build target={} jobs={} format={}", opts.target, opts.jobs, opts.format);
  return 0;
}
