#include "client/sound/score.h"

#include <gtest/gtest.h>

namespace nanommo {
namespace {

TEST(ScoreTest, TheMusicGivesWayOnceTheSongIsThere) {
  Score score;
  score.Update(1.0f, true, false);
  EXPECT_FALSE(score.sounds());
  EXPECT_FLOAT_EQ(score.music(), 1.0f);
  score.Update(Score::kFades / 2.0f, true, true);
  EXPECT_FLOAT_EQ(score.song(), 0.5f);
  EXPECT_FLOAT_EQ(score.music(), 0.5f);
  score.Update(Score::kFades, true, true);
  EXPECT_FLOAT_EQ(score.song(), 1.0f);
}

TEST(ScoreTest, TheMusicComesBack) {
  Score score;
  score.Update(Score::kFades, true, true);
  score.Update(Score::kFades / 4.0f, false, true);
  EXPECT_TRUE(score.sounds());
  score.Update(Score::kFades, false, true);
  EXPECT_FALSE(score.sounds());
  EXPECT_FLOAT_EQ(score.music(), 1.0f);
}

}  // namespace
}  // namespace nanommo
