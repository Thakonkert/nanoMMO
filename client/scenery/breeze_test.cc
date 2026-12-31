#include "client/scenery/breeze.h"

#include <raylib.h>
#include "gtest/gtest.h"

namespace nanommo {
namespace {

TEST(Breeze, RunsWithTheWindAndHarderInAStorm) {
  Breeze breeze;
  breeze.Update(1.0f, {0.0f, 2.0f});
  const float light = breeze.wind().z;
  EXPECT_EQ(breeze.wind().x, 0.0f);
  EXPECT_EQ(breeze.wind().y, 1.0f);
  EXPECT_GT(breeze.drift().y, 2.0f);
  breeze.Update(1.0f, {0.0f, 12.0f});
  EXPECT_GT(breeze.wind().z, light);
  EXPECT_LT(breeze.wind().z, 1.0f);
}

TEST(Breeze, KeepsItsGustsWhereTheyAreInACalm) {
  Breeze breeze;
  breeze.Update(1.0f, {3.0f, 0.0f});
  const Vector2 drift = breeze.drift();
  breeze.Update(5.0f, {0.0f, 0.0f});
  EXPECT_EQ(breeze.drift().x, drift.x);
  EXPECT_EQ(breeze.wind().x, 1.0f);
  EXPECT_EQ(breeze.wind().z, 0.0f);
  EXPECT_EQ(breeze.clock(), 6.0f);
}

TEST(Breeze, WrapsWhereTheGustsRepeat) {
  Breeze breeze;
  for (int k = 0; k < 300; ++k) {
    breeze.Update(1.0f, {-6.0f, 0.0f});
    EXPECT_GE(breeze.drift().x, 0.0f);
    EXPECT_LE(breeze.drift().x, Breeze::kRepeats);
  }
}

}  // namespace
}  // namespace nanommo
