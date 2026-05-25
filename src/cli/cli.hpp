#pragma once

// libcli — C++26-reflection-driven command-line parsing.
//
// Define an option struct, attach annotations, hand it to cli::parse:
//
//   struct [[=cli::program("greet"),
//            =cli::version("0.1.0"),
//            =cli::about("Say hello.")]]
//   Opts {
//     [[=cli::desc("Who to greet"), =cli::positional, =cli::required]]
//     std::string who;
//
//     [[=cli::desc("Greeting volume"),
//       =cli::short_name('v'),
//       =cli::range(0, 11)]]
//     int volume = 5;
//
//     [[=cli::help_flag, =cli::short_name('h')]]   bool help = false;
//     [[=cli::version_flag, =cli::short_name('V')]] bool show_version = false;
//   };
//
//   int main(int argc, char** argv) {
//     auto opts = cli::parse<Opts>(argc, argv);
//     ...
//   }
//
// For subcommands, hand a std::variant of option structs to cli::parse.

#include <cli/annotations.hpp>
#include <cli/builder.hpp>
#include <cli/concepts.hpp>
#include <cli/descriptors.hpp>
#include <cli/detail.hpp>
#include <cli/error.hpp>
#include <cli/help.hpp>
#include <cli/member_info.hpp>
#include <cli/parse.hpp>
#include <cli/validators.hpp>
