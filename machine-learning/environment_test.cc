#include "machine-learning/environment.h"

#include <cmath>
#include <memory>
#include <vector>

#include "gtest/gtest.h"
#include "machine-learning/observation.h"
#include "machine-learning/policy.h"

namespace nanommo {
namespace {

TEST(CreatureEnvironmentTest, HasTheSpacesOfItsCreature) {
  for (const Creature* creature : {&Spider(), &BoneHound()}) {
    CreatureEnvironment env(*creature, 1, std::make_shared<TrainedSteps>(0));
    EXPECT_EQ(env.reset(-1).data.size(), ObservationSize(*creature));
  }
  EXPECT_EQ(ObservationSize(Spider()), 87);
  EXPECT_EQ(ObservationSize(BoneHound()), 51);
}

TEST(CreatureEnvironmentTest, TheGaitCountsForMoreLaterInARun) {
  std::vector<float> rewards;
  for (int64_t steps : {0, 30'000'000}) {
    const auto trained = std::make_shared<TrainedSteps>(steps);
    CreatureEnvironment env(BoneHound(), 1, trained);
    env.Hold({});
    env.HoldGround(0);
    env.reset(-1);
    const std::vector<float> still(BoneHound().joints());
    float reward = 0;
    for (int t = 0; t < 50; t++) {
      reward = env.step(hne::Action::continuous(still)).reward;
    }
    rewards.push_back(reward);
    EXPECT_EQ(*trained, steps + 50);
  }
  EXPECT_GT(rewards[1], rewards[0] + 1);
}

TEST(CreatureEnvironmentTest, AnEpisodeEndsBeforeTheEdgeOfTheGround) {
  const Policy policy = LoadPolicy(NANOMMO_RL_FOLDER "/spider/policy.json");
  CreatureEnvironment env(Spider(), 3, std::make_shared<TrainedSteps>(0));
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
