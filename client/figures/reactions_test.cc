#include "client/figures/reactions.h"

#include <cmath>
#include <cstdint>
#include <vector>

#include "gtest/gtest.h"

#include "client/figures/animator.h"

namespace {

using nanommo::Figure;
using nanommo::Reactions;

constexpr float kFrame = 1.0f / 60;

std::vector<Figure> Facing(bool you = false) {
  return {{.id = 1, .you = !you},
          {.id = 2, .you = you, .position = {0.0f, 0.0f, 2.0f}},
          {.id = 2, .monster = true, .position = {3.0f, 0.0f, 0.0f}}};
}

std::vector<Figure> After(const Reactions& reactions, bool you = false) {
  std::vector<Figure> figures = Facing(you);
  Reactions(reactions).Apply(figures);
  return figures;
}

}  // namespace

TEST(Reactions, ShoveARivalAwayAndLetThemBack) {
  Reactions reactions;
  reactions.HitRival(2, 1, 1.5f);
  reactions.Update(Reactions::kRockIn);

  const std::vector<Figure> struck = After(reactions);

  EXPECT_NEAR(struck[1].position.z, 2.0f + 1.5f * Reactions::kShove, 1e-4f);
  EXPECT_NEAR(struck[1].position.x, 0.0f, 1e-4f);
  EXPECT_NEAR(struck[1].lean, Reactions::kRock, 1e-4f);
  EXPECT_NEAR(struck[1].lean_yaw, 0.0f, 1e-4f);
  EXPECT_GT(struck[1].struck, 0.7f);
  EXPECT_GT(struck[1].flinch, 0.5f);
  EXPECT_EQ(struck[0].struck, 0.0f);
  EXPECT_EQ(struck[2].flash, 0.0f);

  reactions.Update(1.0f);
  const std::vector<Figure> later = After(reactions);
  EXPECT_NEAR(later[1].position.z, 2.0f, 0.01f);
  EXPECT_NEAR(later[1].lean, 0.0f, 0.01f);
  EXPECT_EQ(later[1].struck, 0.0f);
  EXPECT_EQ(later[1].flinch, 0.0f);
}

TEST(Reactions, LeaveYouWhereYouAre) {
  Reactions reactions;
  reactions.HitRival(2, 1, 1.0f);
  reactions.Update(Reactions::kRockIn);

  const std::vector<Figure> struck = After(reactions, true);

  EXPECT_EQ(struck[1].position.z, 2.0f);
  EXPECT_GT(struck[1].lean, 0.2f);
  EXPECT_GT(struck[1].struck, 0.7f);
}

TEST(Reactions, RockAMonsterWhereItIs) {
  Reactions reactions;
  reactions.Hit(2, 1);
  reactions.Update(Reactions::kRockIn);

  const std::vector<Figure> struck = After(reactions);

  EXPECT_EQ(struck[2].position.x, 3.0f);
  EXPECT_NEAR(struck[2].lean, Reactions::kRock, 1e-4f);
  EXPECT_GT(struck[2].flash, 0.7f);
  EXPECT_EQ(struck[1].struck, 0.0f);
}

TEST(Reactions, TakeDamageForThatOfTheMonsterThatStrikes) {
  std::vector<Figure> figures = Facing();
  figures[1].max_health = 100;
  figures[2].to = nanommo::protocol::MOTION_ATTACK;
  figures[2].prey = 2;
  Reactions reactions;
  reactions.Hurt(2, 10);
  reactions.Update(Reactions::kFlinchIn);
  reactions.Apply(figures);

  EXPECT_GT(figures[1].flinch, 0.7f);
  EXPECT_NEAR(figures[1].lean_yaw, std::atan2(-3.0f, 2.0f), 1e-3f);
  EXPECT_LT(figures[1].position.x, 0.0f);
}

TEST(Reactions, TurnRedWithoutABlowInAFire) {
  Reactions reactions;
  reactions.Hurt(2, 10);
  reactions.Update(kFrame);

  const std::vector<Figure> struck = After(reactions);

  EXPECT_GT(struck[1].struck, 0.5f);
  EXPECT_LT(struck[1].struck, 0.7f);
  EXPECT_EQ(struck[1].flinch, 0.0f);
  EXPECT_EQ(struck[1].lean, 0.0f);
  EXPECT_EQ(struck[1].position.z, 2.0f);
}

TEST(Reactions, KnowTheEventOfABlowThatHasBeenSeen) {
  Reactions reactions;
  reactions.HitRival(2, 1, 1.0f);
  reactions.Update(0.2f);
  const float struck = After(reactions)[1].struck;
  reactions.Hurt(2, 10);

  EXPECT_EQ(After(reactions)[1].struck, struck);
}

TEST(Reactions, TurnPaleOnceInAFlurry) {
  Reactions reactions;
  reactions.HitRival(2, 1, 1.0f);
  EXPECT_GT(After(reactions)[1].struck, 0.7f);
  for (int blow = 0; blow < 4; ++blow) {
    reactions.Update(0.1f);
    reactions.HitRival(2, 1, 1.0f);
    EXPECT_LT(After(reactions)[1].struck, 0.7f);
  }
  reactions.Update(Reactions::kFlurry + 0.1f);
  reactions.HitRival(2, 1, 1.0f);
  EXPECT_GT(After(reactions)[1].struck, 0.7f);
}

TEST(Reactions, CarryOnFromTheLastShove) {
  Reactions reactions;
  float last = 2.0f;
  for (int frame = 0; frame < 60; ++frame) {
    if (frame % 6 == 0) {
      reactions.HitRival(2, 1, 1.0f);
    }
    reactions.Update(kFrame);
    std::vector<Figure> figures = Facing();
    reactions.Apply(figures);
    const float now = figures[1].position.z;
    EXPECT_LE(now, 2.0f + Reactions::kShove + 1e-4f);
    EXPECT_GT(now, last - 0.03f) << "frame " << frame;
    last = now;
  }
}
