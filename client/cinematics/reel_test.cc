#include "client/cinematics/reel.h"

#include <string>

#include "gtest/gtest.h"

#include "common/content/cinematics.h"

namespace nanommo {
namespace {

constexpr float kFrame = 1.0f / 60.0f;

cinematics::Cinematic TwoShots() {
  return ParseCinematics(R"pb(
           cinematics {
             id: 1
             name: "Dawn"
             land: "Meadows"
             done: 1
             shots {
               orbit { radius: 5 up: 2 to: 90 }
               seconds: 10
               fade_in: 1
               lines { at: 2 lasts: 3 text: "Twenty letters, dawn." }
               lines { at: 6 lasts: 3 text: "And the second one." }
             }
             shots {
               orbit { radius: 5 up: 2 to: 90 }
               seconds: 4
               fade_out: 1
             }
           }
         )pb")
      ->at(1);
}

void Pass(Reel& reel, float seconds) {
  for (float time = 0.0f; time < seconds; time += kFrame) {
    reel.Advance(kFrame);
  }
}

Reel Showing(float seconds) {
  Reel reel;
  reel.Start(TwoShots());
  Pass(reel, Reel::kLeaves + kFrame);
  Pass(reel, seconds);
  return reel;
}

TEST(ReelTest, GoesFromTheGameToTheShotsAndBack) {
  Reel reel;
  EXPECT_TRUE(reel.idle());
  reel.Start(TwoShots());
  Pass(reel, Reel::kLeaves / 2);
  EXPECT_EQ(reel.phase(), Reel::Phase::kLeaving);
  EXPECT_NEAR(reel.black(), 0.5f, 0.05f);
  EXPECT_FALSE(reel.showing());

  Pass(reel, Reel::kLeaves / 2 + 2 * kFrame);
  EXPECT_EQ(reel.phase(), Reel::Phase::kShowing);
  EXPECT_GT(reel.black(), 0.9f);
  Pass(reel, 5.0f);
  EXPECT_EQ(reel.shot(), 0);
  EXPECT_EQ(reel.black(), 0.0f);
  Pass(reel, 6.0f);
  EXPECT_EQ(reel.shot(), 1);
  Pass(reel, 2.5f);
  EXPECT_GT(reel.black(), 0.3f);

  Pass(reel, 0.6f);
  EXPECT_EQ(reel.phase(), Reel::Phase::kClosing);
  Pass(reel, Reel::kCloses);
  EXPECT_EQ(reel.phase(), Reel::Phase::kReturning);
  EXPECT_GT(reel.black(), 0.7f);
  Pass(reel, Reel::kReturns + kFrame);
  EXPECT_TRUE(reel.idle());
  EXPECT_EQ(reel.black(), 0.0f);
}

TEST(ReelTest, TypesALineAndFadesIt) {
  Reel reel = Showing(1.0f);
  EXPECT_EQ(reel.line(), nullptr);
  EXPECT_EQ(reel.typed(), 0);

  Pass(reel, 1.25f);
  ASSERT_NE(reel.line(), nullptr);
  EXPECT_EQ(reel.line()->text(), "Twenty letters, dawn.");
  EXPECT_NEAR(reel.typed(), 0.25f * Reel::kTyping, 2.0f);
  EXPECT_EQ(reel.line_shown(), 1.0f);

  Pass(reel, 2.65f);
  EXPECT_GT(reel.line_shown(), 0.0f);
  EXPECT_LT(reel.line_shown(), 1.0f);
  Pass(reel, 0.3f);
  EXPECT_EQ(reel.line(), nullptr);
}

TEST(ReelTest, NextShowsTheWholeLineAndThenTheOneAfter) {
  Reel reel = Showing(2.1f);
  reel.Next();
  EXPECT_FALSE(reel.hurries());
  EXPECT_GT(reel.typed(), 1000);

  reel.Next();
  EXPECT_TRUE(reel.hurries());
  Pass(reel, 4.0f / Reel::kHurry + 2 * kFrame);
  EXPECT_FALSE(reel.hurries());
  ASSERT_NE(reel.line(), nullptr);
  EXPECT_EQ(reel.line()->text(), "And the second one.");
  EXPECT_LT(reel.seconds(), 6.2f);

  reel.Next();
  reel.Next();
  Pass(reel, 4.0f / Reel::kHurry + 3 * kFrame);
  EXPECT_EQ(reel.shot(), 1);
  EXPECT_FALSE(reel.hurries());
}

TEST(ReelTest, SkipClosesFromWhereverItIs) {
  Reel early;
  early.Start(TwoShots());
  Pass(early, Reel::kLeaves / 2);
  const float black = early.black();
  early.Skip();
  EXPECT_EQ(early.phase(), Reel::Phase::kReturning);
  EXPECT_NEAR(early.black(), black, 0.01f);

  Reel reel = Showing(3.0f);
  reel.Skip();
  EXPECT_EQ(reel.phase(), Reel::Phase::kClosing);
  Pass(reel, Reel::kCloses / 2);
  EXPECT_NEAR(reel.black(), 0.5f, 0.1f);
  reel.Skip();
  Pass(reel, Reel::kCloses / 2 + kFrame);
  EXPECT_EQ(reel.phase(), Reel::Phase::kReturning);
}

TEST(ReelTest, JumpsToAShot) {
  Reel reel;
  reel.Start(TwoShots());
  reel.JumpTo(1);
  EXPECT_EQ(reel.phase(), Reel::Phase::kShowing);
  EXPECT_EQ(reel.shot(), 1);
  EXPECT_EQ(reel.seconds(), 0.0f);
  reel.JumpTo(9);
  EXPECT_EQ(reel.shot(), 1);
  reel.Stop();
  EXPECT_TRUE(reel.idle());
}

}  // namespace
}  // namespace nanommo
