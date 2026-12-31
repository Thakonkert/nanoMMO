#include "client/sound/ducking.h"

#include "gtest/gtest.h"

namespace nanommo {
namespace {

TEST(Ducking, LowersTheMusicNextToATune) {
  Ducking ducking;
  EXPECT_FLOAT_EQ(ducking.music(), 1.0f);
  ducking.Update(Ducking::kDown / 2.0f, 1.0f);
  EXPECT_GT(ducking.music(), 0.2f);
  EXPECT_LT(ducking.music(), 0.5f);
  ducking.Update(Ducking::kDown, 1.0f);
  EXPECT_FLOAT_EQ(ducking.music(), Ducking::kLowest);
}

TEST(Ducking, LowersItLessForATuneFartherAway) {
  Ducking ducking;
  ducking.Update(60.0f, Ducking::kFull / 2.0f);
  EXPECT_GT(ducking.music(), 2.0f * Ducking::kLowest);
  EXPECT_LT(ducking.music(), 0.5f);
}

TEST(Ducking, BringsTheMusicBackSlowlyOnceTheTuneIsOver) {
  Ducking ducking;
  ducking.Update(60.0f, 1.0f);
  ducking.Update(Ducking::kUp / 2.0f, 0.0f);
  EXPECT_LT(ducking.music(), 0.5f);
  ducking.Update(Ducking::kUp, 0.0f);
  EXPECT_FLOAT_EQ(ducking.music(), 1.0f);
}

}  // namespace
}  // namespace nanommo
