#include "common/content/fireworks.h"

#include <string>

#include "absl/status/statusor.h"
#include "gtest/gtest.h"

#include "common/content/text.h"

namespace {

using nanommo::ParseFireworks;

std::string Shell(const std::string& layer, const std::string& more = "") {
  return "fireworks { name: \"a\" radius: 10 climbs: 1 layers { reach: 1 "
         "color: 0xFFFFFFFF lasts: 2 tail: 0.5 wide: 0.5 " +
         layer + " } } " + more;
}

std::string Show(const std::string& more) {
  return Shell("stars: 9",
               "shows { land: \"Meadows\" every: 60 lasts: 20 apart: 2 "
               "volley: 2 outer: 50 low: 30 high: 40 " +
                   more + " }");
}

}  // namespace

TEST(Fireworks, ReadsTheGamesOwn) {
  const absl::StatusOr<std::string> text =
      nanommo::ReadFile(NANOMMO_CONTENT "/fireworks.txtpb");
  ASSERT_TRUE(text.ok()) << text.status();
  const auto file = ParseFireworks(*text);
  ASSERT_TRUE(file.ok()) << file.status();
  EXPECT_GE(file->fireworks_size(), 6);
}

TEST(Fireworks, RefusesTooManyStarsAndNone) {
  EXPECT_TRUE(ParseFireworks(Shell("stars: 240")).ok());
  EXPECT_FALSE(ParseFireworks(Shell("stars: 241")).ok());
  EXPECT_FALSE(ParseFireworks(Shell("stars: 0")).ok());
}

TEST(Fireworks, NeedsLinesForADrawingAlone) {
  const std::string line = "lines { points { x: 0 } points { x: 1 } }";
  EXPECT_TRUE(ParseFireworks(Shell("stars: 9 shape: DRAWING " + line)).ok());
  EXPECT_FALSE(ParseFireworks(Shell("stars: 9 shape: DRAWING")).ok());
  EXPECT_FALSE(ParseFireworks(Shell("stars: 9 " + line)).ok());
  EXPECT_FALSE(
      ParseFireworks(Shell("stars: 9 shape: DRAWING lines { points { x: 0 } }"))
          .ok());
}

TEST(Fireworks, RefusesANameTwice) {
  const auto twice = ParseFireworks(Shell("stars: 9", Shell("stars: 9")));
  ASSERT_FALSE(twice.ok());
  EXPECT_NE(twice.status().message().find("taken"), std::string::npos);
}

TEST(Fireworks, AShowNamesFireworksThatExist) {
  EXPECT_TRUE(ParseFireworks(Show("kinds: \"a\"")).ok());
  EXPECT_TRUE(ParseFireworks(Show("kinds: \"a\" finale: \"a\"")).ok());
  EXPECT_FALSE(ParseFireworks(Show("")).ok());
  EXPECT_FALSE(ParseFireworks(Show("kinds: \"b\"")).ok());
  EXPECT_FALSE(ParseFireworks(Show("kinds: \"a\" finale: \"b\"")).ok());
}

TEST(Fireworks, AShowHasDaysOfAYear) {
  EXPECT_TRUE(ParseFireworks(Show("kinds: \"a\" first: 1231 last: 106")).ok());
  EXPECT_FALSE(ParseFireworks(Show("kinds: \"a\" first: 1231")).ok());
  EXPECT_FALSE(ParseFireworks(Show("kinds: \"a\" first: 1331 last: 106")).ok());
}
