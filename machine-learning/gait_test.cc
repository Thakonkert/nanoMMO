#include "machine-learning/gait.h"

#include <string>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

namespace nanommo {
namespace {

using ::testing::ElementsAre;
using ::testing::IsEmpty;

std::vector<std::string> InTheAir(const Creature& creature, double phase,
                                  bool moving = true) {
  std::vector<std::string> legs;
  for (size_t i = 0; i < creature.legs.size(); i++) {
    const PlannedFoot foot =
        Planned(creature, static_cast<int>(i), phase, moving);
    if (!foot.down) legs.push_back(creature.legs[i].name);
  }
  return legs;
}

TEST(GaitTest, TheTwoHalvesOfTheSpiderTrade) {
  EXPECT_THAT(InTheAir(Spider(), 0.225), ElementsAre("L1", "L3", "R2", "R4"));
  EXPECT_THAT(InTheAir(Spider(), 0.725), ElementsAre("L2", "L4", "R1", "R3"));
}

TEST(GaitTest, TheDiagonalsOfTheBoneHoundTrade) {
  EXPECT_THAT(InTheAir(BoneHound(), 0.225), ElementsAre("HL", "FR"));
  EXPECT_THAT(InTheAir(BoneHound(), 0.725), ElementsAre("HR", "FL"));
}

TEST(GaitTest, TheLegsOfTheSkeletonTakeTurns) {
  EXPECT_THAT(InTheAir(Skeleton(), 0.225), ElementsAre("L"));
  EXPECT_THAT(InTheAir(Skeleton(), 0.725), ElementsAre("R"));
}

TEST(GaitTest, AFootIsHighestInTheMiddleOfItsSwing) {
  EXPECT_DOUBLE_EQ(Planned(Spider(), 0, 0.225, true).height, 0.035);
  EXPECT_LT(Planned(Spider(), 0, 0.1, true).height, 0.035);
  EXPECT_EQ(Planned(Spider(), 0, 0.725, true).height, 0);
}

TEST(GaitTest, AFootSwingsAheadAndGoesBackOnTheGround) {
  const double swing = Spider().swing;
  EXPECT_DOUBLE_EQ(Planned(Spider(), 0, 0, true).ahead, -0.5);
  EXPECT_NEAR(Planned(Spider(), 0, swing / 2, true).ahead, 0, 1e-9);
  EXPECT_DOUBLE_EQ(Planned(Spider(), 0, swing, true).ahead, 0.5);
  EXPECT_NEAR(Planned(Spider(), 0, (1 + swing) / 2, true).ahead, 0, 1e-9);
  EXPECT_EQ(Planned(Spider(), 0, 0, false).ahead, 0);
}

TEST(GaitTest, AllDownBetweenTheHalvesAndStandingStill) {
  for (const Creature* creature : {&Spider(), &BoneHound(), &Skeleton()}) {
    EXPECT_THAT(InTheAir(*creature, 0.47), IsEmpty());
    EXPECT_THAT(InTheAir(*creature, 0.97), IsEmpty());
    EXPECT_THAT(InTheAir(*creature, 0.225, false), IsEmpty());
  }
  EXPECT_FALSE(Moving({}));
  EXPECT_TRUE(Moving({.forward = 0.4}));
  EXPECT_TRUE(Moving({.turn = 0.8}));
}

}  // namespace
}  // namespace nanommo
