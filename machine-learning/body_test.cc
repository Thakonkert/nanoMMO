#include "machine-learning/body.h"

#include <algorithm>
#include <vector>

#include "gtest/gtest.h"

namespace nanommo {
namespace {

class CreatureBodyTest : public testing::TestWithParam<const Creature*> {};

INSTANTIATE_TEST_SUITE_P(All, CreatureBodyTest,
                         testing::Values(&Spider(), &BoneHound(), &Skeleton()),
                         [](const auto& test) {
                           if (test.param == &Spider()) return "Spider";
                           return test.param == &Skeleton() ? "Skeleton"
                                                            : "BoneHound";
                         });

TEST_P(CreatureBodyTest, StandsOnAllItsFeet) {
  const Creature& creature = *GetParam();
  CreatureBody body(creature);
  body.Reset(0, 0, 0, 0.5);
  const std::vector<float> still(creature.joints());
  for (int t = 0; t < 100; t++) body.Step(still);
  EXPECT_GT(body.data().qpos[2], creature.low_height);
  EXPECT_LT(body.Sense().down[2], -0.99);
  EXPECT_FALSE(body.Fallen(body.data().qpos[2]));
  for (bool down : body.FeetDown()) EXPECT_TRUE(down);
}

TEST_P(CreatureBodyTest, FeetLeaveTheGroundWhenTheLegsLift) {
  const Creature& creature = *GetParam();
  CreatureBody body(creature);
  body.Reset(0, 0, 0, 0);
  std::vector<float> lift(creature.joints());
  for (size_t i = 1; i < lift.size(); i += creature.joints_per_leg) lift[i] = 1;
  size_t fewest = creature.legs.size();
  for (int t = 0; t < 100; t++) {
    body.Step(lift);
    size_t down = 0;
    for (bool foot : body.FeetDown()) down += foot;
    if (t > 20) fewest = std::min(fewest, down);
  }
  EXPECT_LT(fewest, creature.legs.size());
}

TEST_P(CreatureBodyTest, HasItsStandingHeightWithTheFeetOnTheGround) {
  const Creature& creature = *GetParam();
  CreatureBody body(creature);
  body.Reset(0, 0, 0, 0);
  for (const auto& foot : body.Feet()) {
    EXPECT_NEAR(foot[2] - creature.foot_radius, 0.03, 0.009);
  }
}

TEST(FindCreatureTest, KnowsThemByName) {
  EXPECT_EQ(FindCreature("spider"), &Spider());
  EXPECT_EQ(FindCreature("bone-hound"), &BoneHound());
  EXPECT_EQ(FindCreature("skeleton"), &Skeleton());
  EXPECT_EQ(FindCreature("dragon"), nullptr);
}

}  // namespace
}  // namespace nanommo
