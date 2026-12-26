#include "client/figures/lazy_characters.h"

#include <memory>

#include <gtest/gtest.h>

TEST(LazyCharacters, BuildsEachOnceWhenItsFirstAskedFor) {
  int built = 0;
  nanommo::LazyCharacters looks;
  looks.Add(3, [&built] {
    ++built;
    return std::unique_ptr<nanommo::Characters>();
  });
  EXPECT_TRUE(looks.contains(3));
  EXPECT_FALSE(looks.contains(4));
  EXPECT_EQ(looks.Find(4), nullptr);
  EXPECT_EQ(built, 0);
  EXPECT_EQ(looks.Find(3), nullptr);
  EXPECT_EQ(looks.Find(3), nullptr);
  EXPECT_EQ(built, 1);
}
