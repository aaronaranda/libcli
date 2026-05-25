// 01_hello.cpp — the smallest libcli program: one positional argument.
//
//   $ 01_hello world
//   Hello, world!

#include <cli/cli.hpp>

#include <print>
#include <string>

struct [[=cli::program("hello"),
         =cli::about("Greet someone by name.")]]
Opts {
  [[=cli::desc("Who to greet"),
    =cli::positional, 
    =cli::required]]
  std::string who;
};

int main(int argc, char **argv) {
  auto opts = cli::parse<Opts>(argc, argv);
  std::println("Hello, {}!", opts.who);
  return 0;
}
