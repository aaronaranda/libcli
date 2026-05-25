#include <cli/cli.hpp>
#include <gtest/gtest.h>

namespace {


struct [[=cli::program("plantest"),
         =cli::version("1.2.3"),
         =cli::about("Exercise the plan builder.")]] 
Fixture {

  [[=cli::desc("Input path"),
    =cli::positional,
    =cli::required]] 
  std::string input;

  [[=cli::desc("Verbose mode"), 
    =cli::short_name('v')]] 
  bool verbose = false;

  [[=cli::desc("Port number"),
    =cli::short_name('p'),
    =cli::value_name("PORT")]] 
  int port = 0;

  [[=cli::desc("Include directories"),
    =cli::short_name('I'),
    =cli::long_name("include")]]
  std::vector<std::string> includes;

  [[=cli::desc("Repeat for more verbosity"),
    =cli::short_name('q'),
    =cli::repeatable ]] 
  int quiet_level = 0;
};

} // namespace

TEST(descriptors, program_level_annotations_populated) {
  constexpr auto plan = cli::build<Fixture>();

  static_assert(std::string_view{plan.name} == "plantest");
  static_assert(std::string_view{plan.version} == "1.2.3");
  static_assert(std::string_view{plan.about} == "Exercise the plan builder.");
  static_assert(plan.epilog == nullptr);
  static_assert(plan.usage == nullptr);

  EXPECT_STREQ(plan.name, "plantest");
  EXPECT_STREQ(plan.version, "1.2.3");
}

TEST(descriptors, member_partition_between_positional_and_options) {
  constexpr auto plan = cli::build<Fixture>();
  static_assert(plan.positionals.size() == 1);
  static_assert(plan.options.size() == 4);
  EXPECT_EQ(plan.positionals.size(), 1u);
  EXPECT_EQ(plan.options.size(), 4u);
}

TEST(descriptors, positional_descriptor_fields) {
  constexpr auto plan = cli::build<Fixture>();
  constexpr auto &pos = plan.positionals[0];

  static_assert(std::string_view{pos.name} == "input");
  static_assert(std::string_view{pos.desc} == "Input path");
  static_assert(pos.is_required);
  static_assert(!pos.is_vector);
  static_assert(!pos.is_hidden);
  EXPECT_STREQ(pos.name, "input");
}

TEST(descriptors, bool_flag_descriptor) {
  constexpr auto plan = cli::build<Fixture>();
  constexpr auto &opt = plan.options[0]; // verbose

  static_assert(std::string_view{opt.long_name} == "verbose");
  static_assert(opt.short_name == 'v');
  static_assert(opt.kind == cli::option_kind::bool_flag);
  static_assert(opt.value_name == nullptr);
  EXPECT_EQ(opt.kind, cli::option_kind::bool_flag);
}

TEST(descriptors, scalar_with_value_name) {
  constexpr auto plan = cli::build<Fixture>();
  constexpr auto &opt = plan.options[1]; // port

  static_assert(std::string_view{opt.long_name} == "port");
  static_assert(opt.short_name == 'p');
  static_assert(opt.kind == cli::option_kind::scalar);
  static_assert(std::string_view{opt.value_name} == "PORT");
  EXPECT_EQ(opt.kind, cli::option_kind::scalar);
}

TEST(descriptors, vector_option_with_long_name_override) {
  constexpr auto plan = cli::build<Fixture>();
  constexpr auto &opt = plan.options[2]; // includes -> --include

  static_assert(std::string_view{opt.long_name} == "include");
  static_assert(opt.short_name == 'I');
  static_assert(opt.kind == cli::option_kind::vector);
}

TEST(descriptors, repeatable_int_classified_as_counter) {
  constexpr auto plan = cli::build<Fixture>();
  constexpr auto &opt = plan.options[3]; // quiet_level

  static_assert(opt.kind == cli::option_kind::counter);
  static_assert(opt.short_name == 'q');
}

TEST(descriptors, invoke_pointers_are_non_null) {
  constexpr auto plan = cli::build<Fixture>();
  for (const auto &opt : plan.options) {
    EXPECT_NE(opt.invoke, nullptr);
  }
  for (const auto &pos : plan.positionals) {
    EXPECT_NE(pos.invoke, nullptr);
  }
}

TEST(descriptors, bool_invoke_sets_member_true) {
  Fixture opts{};
  constexpr auto plan = cli::build<Fixture>();
  // options[0] is verbose
  bool ok = plan.options[0].invoke(&opts, "");
  EXPECT_TRUE(ok);
  EXPECT_TRUE(opts.verbose);
}

TEST(descriptors, scalar_invoke_parses_value) {
  Fixture opts{};
  constexpr auto plan = cli::build<Fixture>();
  // options[1] is port
  bool ok = plan.options[1].invoke(&opts, "9090");
  EXPECT_TRUE(ok);
  EXPECT_EQ(opts.port, 9090);
}

TEST(descriptors, vector_invoke_appends) {
  Fixture opts{};
  constexpr auto plan = cli::build<Fixture>();
  // options[2] is includes
  EXPECT_TRUE(plan.options[2].invoke(&opts, "foo.h"));
  EXPECT_TRUE(plan.options[2].invoke(&opts, "bar.h"));
  ASSERT_EQ(opts.includes.size(), 2u);
  EXPECT_EQ(opts.includes[0], "foo.h");
  EXPECT_EQ(opts.includes[1], "bar.h");
}

TEST(descriptors, counter_invoke_increments) {
  Fixture opts{};
  constexpr auto plan = cli::build<Fixture>();
  // options[3] is quiet_level
  plan.options[3].invoke(&opts, "");
  plan.options[3].invoke(&opts, "");
  plan.options[3].invoke(&opts, "");
  EXPECT_EQ(opts.quiet_level, 3);
}

TEST(descriptors, positional_invoke_parses_into_member) {
  Fixture opts{};
  constexpr auto plan = cli::build<Fixture>();
  bool ok = plan.positionals[0].invoke(&opts, "/tmp/in.txt");
  EXPECT_TRUE(ok);
  EXPECT_EQ(opts.input, "/tmp/in.txt");
}
