#include "server/world/audience.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <utility>

#include "absl/status/status.h"
#include "gtest/gtest.h"

#include "common/content/cinematics.h"
#include "common/content/content.h"
#include "common/terrain/terrain.h"
#include "server/testing/test_content.h"
#include "server/world/monsters.h"
#include "server/world/world.h"

namespace nanommo {
namespace {

using std::chrono::milliseconds;

constexpr uint32_t kDawn = 1;
constexpr uint32_t kDusk = 2;

std::shared_ptr<const Content> WithCinematics() {
  Content content = *ReadContent(NANOMMO_CONTENT);
  content.cinematics = *ParseCinematics(R"pb(
    cinematics {
      id: 1
      name: "Dawn"
      land: "Meadows"
      new_character: true
      shots {
        orbit { radius: 5 up: 2 to: 90 }
        seconds: 5
      }
    }
    cinematics {
      id: 2
      name: "Dusk"
      land: "Meadows"
      done: 1
      shots {
        orbit { radius: 5 up: 2 to: 90 }
        seconds: 5
      }
    }
  )pb");
  return std::make_shared<const Content>(std::move(content));
}

class AudienceTest : public ::testing::Test {
 protected:
  AudienceTest() { world_.Join(1, {.name = "alice", .x = 2.0f}); }

  const Player& alice() const { return world_.players().at(1); }

  void Run(milliseconds time) {
    for (milliseconds passed{0}; passed < time; passed += milliseconds(50)) {
      world_.Step(milliseconds(50));
    }
  }

  World world_{1, Terrain(), WithCinematics()};
};

TEST_F(AudienceTest, KeepsMonstersAndHarmFromAPlayerWhoWatches) {
  world_.Spawn(MonsterOf(testing::Skeleton(), 3.0f, 0.0f));
  ASSERT_TRUE(world_.Watch(1, kDawn).ok());
  Run(milliseconds(7500));
  EXPECT_TRUE(alice().shelter.on());
  EXPECT_EQ(alice().health, 100);

  Run(milliseconds(12000));
  EXPECT_FALSE(alice().shelter.on());
  EXPECT_LT(alice().health, 100);
}

TEST_F(AudienceTest, StartsOnceForThoseItIsFor) {
  EXPECT_EQ(world_.Watch(1, kDusk).code(), absl::StatusCode::kNotFound);
  EXPECT_EQ(world_.Watch(1, 99).code(), absl::StatusCode::kNotFound);
  EXPECT_EQ(world_.Watch(5, kDawn).code(), absl::StatusCode::kNotFound);
  EXPECT_FALSE(alice().shelter.on());

  const uint32_t revision = alice().quests_revision;
  ASSERT_TRUE(world_.Watch(1, kDawn).ok());
  EXPECT_TRUE(alice().flags.contains(WatchedFlag(kDawn)));
  EXPECT_GT(alice().quests_revision, revision);
  world_.StopWatching(1);
  EXPECT_FALSE(alice().shelter.on());
  EXPECT_EQ(world_.Watch(1, kDawn).code(), absl::StatusCode::kNotFound);
  EXPECT_FALSE(alice().shelter.on());
}

TEST_F(AudienceTest, StaysInItsLand) {
  world_.Join(2, {.name = "bob", .land = 1});
  EXPECT_EQ(world_.Watch(2, kDawn).code(), absl::StatusCode::kNotFound);
}

TEST_F(AudienceTest, AStepEndsTheShelter) {
  ASSERT_TRUE(world_.Watch(1, kDawn).ok());
  world_.SetInput(1, 0.0f, 1.0f, false);
  Run(milliseconds(500));
  EXPECT_TRUE(alice().shelter.on());
  Run(milliseconds(500));
  EXPECT_FALSE(alice().shelter.on());
}

TEST_F(AudienceTest, GivesNoShelterFromAFight) {
  world_.Spawn(MonsterOf(testing::Skeleton(), 3.0f, 0.0f));
  Run(milliseconds(1000));
  ASSERT_TRUE(world_.Watch(1, kDawn).ok());
  EXPECT_TRUE(alice().flags.contains(WatchedFlag(kDawn)));
  EXPECT_FALSE(alice().shelter.on());
}

}  // namespace
}  // namespace nanommo
