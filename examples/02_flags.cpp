// 02_flags.cpp — boolean flags, scalar options with short names, default values.
//
//   $ 02_flags --port 9090 --verbose
//   listening on 0.0.0.0:9090 (verbose=true)

#include <cli/cli.hpp>

#include <print>
#include <string>

struct [[=cli::program("serve"),
         =cli::about("Toy server demonstrating flag-style options.")]]
Opts {
  [[=cli::desc("Bind address"), =cli::short_name('H')]]
  std::string host = "0.0.0.0";

  [[=cli::desc("Listen port"), =cli::short_name('p'), =cli::value_name("PORT")]]
  int port = 8080;

  [[=cli::desc("Print extra logging"), =cli::short_name('v')]]
  bool verbose = false;
};

int main(int argc, char **argv) {
  auto opts = cli::parse<Opts>(argc, argv);
  std::println("listening on {}:{} (verbose={})", opts.host, opts.port, opts.verbose);
  return 0;
}
