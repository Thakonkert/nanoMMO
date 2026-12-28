#include "machine-learning/environment.h"

#include <cmath>
#include <vector>

#include "gtest/gtest.h"
#include "machine-learning/observation.h"
#include "machine-learning/policy.h"

namespace nanommo {
namespace {

TEST(CreatureEnvironmentTest, HasTheSpacesOfItsCreature) {
  for (const Creature* creature : {&Spider(), &BoneHound(), &Skeleton()}) {
    CreatureEnvironment env(*creature, 1);
    EXPECT_EQ(env.reset(-1).data.size(), ObservationSize(*creature));
  }
  EXPECT_EQ(ObservationSize(Spider()), 87);
  EXPECT_EQ(ObservationSize(BoneHound()), 51);
  EXPECT_EQ(ObservationSize(Skeleton()), 45);
}

TEST(CreatureEnvironmentTest, FeetInTheirPlacesEarnMostWhenAskedToStand) {
  std::vector<float> rewards;
  for (const float apart : {0.0f, 0.4f}) {
    CreatureEnvironment env(Spider(), 1);
    env.Hold({});
    env.HoldGround(0);
    env.reset(-1);
    std::vector<float> action(Spider().joints());
    for (size_t i = 0; i < action.size(); i += 3) action[i] = apart;
    float reward = 0;
    for (int t = 0; t < 100; t++) {
      reward = env.step(hne::Action::continuous(action)).reward;
    }
    rewards.push_back(reward);
  }
  EXPECT_GT(rewards[0], 8);
  EXPECT_LT(rewards[1], rewards[0] - 1);
}

TEST(CreatureEnvironmentTest, AnEpisodeEndsBeforeTheEdgeOfTheGround) {
  const Policy policy = LoadPolicy(NANOMMO_RL_FOLDER "/spider/policy.json");
  CreatureEnvironment env(Spider(), 3);
  env.Hold({.forward = Spider().fastest.forward});
  env.HoldGround(0);
  hne::StepResult r{.observation = env.reset(-1)};
  int steps = 0;
  while (!r.truncated && !r.terminated) {
    std::vector<float> action(Spider().joints());
    policy.net.forward(r.observation.data, action);
    r = env.step(hne::Action::continuous(action));
    steps++;
  }
  EXPECT_TRUE(r.truncated);
  EXPECT_LT(steps, 1000);
  EXPECT_LT(std::abs(env.body().data().qpos[0]), kGroundSize);
  EXPECT_LT(std::abs(env.body().data().qpos[1]), kGroundSize);
}

}  // namespace
}  // namespace nanommo
