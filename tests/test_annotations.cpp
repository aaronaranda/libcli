// Sanity checks for the cstr / view_of compile-time-string round trip.

#include <cli/cli.hpp>

#include <gtest/gtest.h>

#include <meta>
#include <string_view>

struct AnnotatedField {
  [[=cli::desc("hello world"), =cli::short_name('h')]]
  int x;
};

struct WithPositional {
  [[=cli::desc("p"), =cli::positional]]
  int x;
};

TEST(annotations, get_desc_returns_attached_text) {
  constexpr auto ctx = std::meta::access_context::current();
  constexpr auto members =
    std::define_static_array(std::meta::nonstatic_data_members_of(^^AnnotatedField, ctx));
  static_assert(members.size() == 1);

  constexpr auto desc_ann = cli::detail::get_annotation<cli::desc>(members[0]);
  static_assert(desc_ann.has_value());

  constexpr std::string_view text = cli::view_of<desc_ann->text>;
  EXPECT_EQ(text, "hello world");
}

TEST(annotations, get_short_name_returns_attached_char) {
  constexpr auto ctx = std::meta::access_context::current();
  constexpr auto members =
    std::define_static_array(std::meta::nonstatic_data_members_of(^^AnnotatedField, ctx));
  constexpr auto sn = cli::detail::get_annotation<cli::short_name>(members[0]);
  static_assert(sn.has_value());
  EXPECT_EQ(sn->c, 'h');
}

TEST(annotations, missing_annotation_returns_nullopt) {
  constexpr auto ctx = std::meta::access_context::current();
  constexpr auto members =
    std::define_static_array(std::meta::nonstatic_data_members_of(^^AnnotatedField, ctx));
  constexpr auto vn = cli::detail::get_annotation<cli::value_name>(members[0]);
  static_assert(!vn.has_value());
  SUCCEED();
}

TEST(annotations, has_tag_detects_positional) {
  constexpr auto ctx = std::meta::access_context::current();
  constexpr auto members =
    std::define_static_array(std::meta::nonstatic_data_members_of(^^WithPositional, ctx));
  static_assert(cli::detail::has_tag<cli::positional_tag>(members[0]));
  static_assert(!cli::detail::has_tag<cli::required_tag>(members[0]));
  SUCCEED();
}
