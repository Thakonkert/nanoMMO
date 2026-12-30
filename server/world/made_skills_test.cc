#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "absl/status/status.h"
#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/made.h"
#include "common/content/skills.h"
#include "common/protocol/nanommo.pb.h"
#include "common/terrain/terrain.h"
#include "server/testing/test_content.h"
#include "server/world/monsters.h"
#include "server/world/world.h"

namespace {

constexpr std::chrono::milliseconds kTick(50);
constexpr uint32_t kPlayer = 1;
constexpr uint32_t kSlash = 1;
constexpr uint32_t kSpin = 4;
constexpr uint32_t kLeap = 5;
constexpr uint32_t kSlam = 6;
constexpr uint32_t kBolt = 1;
constexpr uint32_t kFire = 4;

class MadeSkillsInAWorld : public ::testing::Test {
 protected:
  MadeSkillsInAWorld() { world_.Join(kPlayer, {.name = "alice"}); }

  static nanommo::protocol::Design DesignOf(const std::vector<uint32_t>& beats,
                                            const std::string& name = "Whirl") {
    nanommo::protocol::Design design;
    design.mutable_beats()->Add(beats.begin(), beats.end());
    design.set_name(name);
    return design;
  }

  uint32_t SpawnAt(float z) {
    nanommo::monsters::Kind kind = nanommo::testing::Skeleton();
    kind.set_max_health(1000);
    const uint32_t id = world_.Spawn(nanommo::MonsterOf(kind, 0.0f, z));
    world_.Pick(kPlayer, id);
    return id;
  }

  const nanommo::Player& player() const { return world_.players().at(kPlayer); }

  std::shared_ptr<const nanommo::Content> content_ = nanommo::testing::With(
      nanommo::testing::Sword(), nanommo::ReadContent(NANOMMO_CONTENT)->skills);
  nanommo::World world_{1, nanommo::Terrain(), content_};
};

TEST_F(MadeSkillsInAWorld, ArriveWithTheirRecipeAsTheId) {
  nanommo::protocol::Design design = DesignOf({kSlash, kSpin, kSlam});
  design.add_parts(kFire);
  ASSERT_EQ(world_.Design(kPlayer, design), absl::OkStatus());
  const uint32_t id =
      nanommo::MadeId({.beats = {kSlash, kSpin, kSlam}, .element = kFire});
  EXPECT_TRUE(player().skills.contains(id));
  EXPECT_EQ(player().designs.at(id), "Whirl");
  EXPECT_EQ(world_.Design(kPlayer, design).code(),
            absl::StatusCode::kAlreadyExists);
}

TEST_F(MadeSkillsInAWorld, TakeTwoToFiveMovesOfWhichOneHits) {
  for (const std::vector<uint32_t>& beats :
       {std::vector<uint32_t>{kSlash}, std::vector<uint32_t>{kLeap, kLeap},
        std::vector<uint32_t>{kSlash, 30}, std::vector<uint32_t>{kSlash, 0, 1},
        std::vector<uint32_t>(6, kSlash)}) {
    EXPECT_EQ(world_.Design(kPlayer, DesignOf(beats)).code(),
              absl::StatusCode::kInvalidArgument);
  }
  nanommo::protocol::Design shaped = DesignOf({kSlash, kSlam});
  shaped.add_parts(kBolt);
  EXPECT_EQ(world_.Design(kPlayer, shaped).code(),
            absl::StatusCode::kInvalidArgument);
  EXPECT_TRUE(player().designs.empty());
}

TEST_F(MadeSkillsInAWorld, DealTheDamageOfEachMoveAtItsBlow) {
  const uint32_t id = nanommo::MadeId({.beats = {kSlash, kSpin, kSlam}});
  const uint32_t skeleton = SpawnAt(1.5f);
  world_.UseSkill(kPlayer, id);
  world_.Step(kTick);
  EXPECT_NE(player().motion, nanommo::Motion::kSkill);

  ASSERT_EQ(world_.Design(kPlayer, DesignOf({kSlash, kSpin, kSlam})),
            absl::OkStatus());
  const nanommo::Composed& made = *content_->skills.made->Look(id);
  std::vector<int> dealt;
  int health = 1000;
  world_.UseSkill(kPlayer, id);
  for (int tick = 0; tick < 60; ++tick) {
    world_.Step(kTick);
    if (const int now = world_.monsters().at(skeleton).health; now != health) {
      dealt.push_back(health - now);
      health = now;
    }
  }
  EXPECT_EQ(dealt, (std::vector<int>{static_cast<int>(made.steps[0].damage),
                                     static_cast<int>(made.steps[1].damage),
                                     static_cast<int>(made.steps[2].damage)}));
  EXPECT_TRUE(player().cooldowns.contains(id));
}

TEST_F(MadeSkillsInAWorld, StopShortOfTheTarget) {
  constexpr float kShort = 1.15f;
  constexpr float kStrides = 1.3f + 1.3f + 0.4f + 0.4f;
  const uint32_t id = nanommo::MadeId({.beats = {kLeap, kSlash, kSlash}});
  ASSERT_EQ(world_.Design(kPlayer, DesignOf({kLeap, kSlash, kSlash})),
            absl::OkStatus());
  const uint32_t skeleton = SpawnAt(2.0f);
  world_.UseSkill(kPlayer, id);
  const float start = player().z.metres();
  float before = start;
  for (int tick = 0; tick < 40; ++tick) {
    const float target = world_.monsters().at(skeleton).z.metres();
    world_.Step(kTick);
    if (const float now = player().z.metres(); now > before) {
      EXPECT_GE(target - now, kShort);
      before = now;
    }
  }
  EXPECT_LT(world_.monsters().at(skeleton).health, 1000);
  EXPECT_GT(before, start);
  EXPECT_LT(before - start, kStrides);
}

}  // namespace
