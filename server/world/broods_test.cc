#include "server/world/broods.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <ranges>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/world.h"
#include "common/terrain/lands.h"
#include "common/terrain/terrain.h"
#include "server/testing/test_content.h"
#include "server/world/field.h"
#include "server/world/world.h"

namespace {

constexpr std::chrono::milliseconds kTick(50);
constexpr uint32_t kConcordia = 1;
constexpr uint32_t kFortuna = 2;
constexpr float kWolf = 40.0f;

std::shared_ptr<const nanommo::Content> Standards() {
  nanommo::Content content{.items = nanommo::testing::Sword()};
  content.monsters = *nanommo::ParseMonsters(R"pb(
    kinds {
      id: 1
      name: "Guardian"
      level: 10
      max_health: 150
      fight { damage: 5 swing_ms: 900 hit_ms: 650 reach: 1.2 sight: 3 leash: 5 }
      skills {
        id: 1
        name: "Slam"
        size: 3
        telegraph_ms: 2000
        damage: 30
        cooldown_ms: 10000
        range: 1.5
      }
      phases { health: 100 skills: 1 }
    }
    kinds {
      id: 2
      name: "Small Guardian"
      level: 10
      max_health: 30
      fight { damage: 5 swing_ms: 900 hit_ms: 650 reach: 1.2 sight: 6 leash: 8 }
    }
    kinds {
      id: 4
      name: "Barrier"
      level: 10
      max_health: 50
      fight { girth: 3 reach: 3.5 }
      look { barrier: true height: 5 }
    }
  )pb");
  content.factions = *nanommo::ParseFactions(R"pb(
    factions { id: 1 name: "Concordia" color: 0x4A90E2FF herald: 7 }
    factions { id: 2 name: "Fortuna" color: 0xE8C547FF herald: 8 }
  )pb");
  for (const float x : {0.0f, kWolf}) {
    nanommo::campus::Point* point = content.campus.add_points();
    point->set_id(content.campus.points_size());
    point->set_name("Eagle");
    point->set_x(x);
    point->set_warden(1);
    point->set_guardian(1);
    point->set_barrier(4);
  }
  nanommo::campus::Brood* brood = content.campus.mutable_brood();
  brood->set_kind(2);
  brood->set_count(3);
  brood->set_most(5);
  brood->set_every_s(4);
  brood->set_lasts_s(30);
  return std::make_shared<const nanommo::Content>(std::move(content));
}

nanommo::Terrain LevelField() {
  nanommo::IslandShape shape =
      nanommo::PlainShape(*nanommo::ReadWorld(NANOMMO_CONTENT));
  shape.pads.push_back({.x = kWolf / 2,
                        .z = 0.0f,
                        .radius = kWolf,
                        .height = 2.0f,
                        .fade = 6.0f,
                        .open = kWolf + 6.0f});
  return nanommo::Terrain(1, shape);
}

class Campus : public nanommo::World {
 public:
  Campus() : World(1, LevelField(), Standards()) { battlefield().Reset(); }

  void RunFor(std::chrono::milliseconds time) {
    for (auto run = std::chrono::milliseconds::zero(); run < time;
         run += kTick) {
      Step(kTick);
    }
  }

  std::vector<nanommo::Monster> Small() const {
    std::vector<nanommo::Monster> small;
    battlefield()
        .field()
        ->units()
        .view<const nanommo::Monster, const nanommo::Spawned>()
        .each([&](const nanommo::Monster& monster, const nanommo::Spawned&) {
          small.push_back(monster);
        });
    return small;
  }

  std::size_t Alive() const {
    return std::ranges::count_if(Small(), [](const nanommo::Monster& monster) {
      return monster.motion != nanommo::Motion::kDead;
    });
  }
};

nanommo::Player Sworn(uint32_t faction, float x, float z = 0.0f) {
  return {.name = "arthur",
          .faction = faction,
          .x = x,
          .z = z,
          .land = nanommo::BattleLand()};
}

}  // namespace

TEST(Broods, AGuardianOfAFactionSendsOutAGroupOnATimer) {
  Campus world;
  world.RunFor(std::chrono::seconds(5));
  EXPECT_EQ(world.Alive(), 0u);

  world.battlefield().field()->Hold(1, kConcordia);
  world.RunFor(std::chrono::milliseconds(3900));
  EXPECT_EQ(world.Alive(), 0u);
  world.RunFor(std::chrono::milliseconds(200));
  EXPECT_EQ(world.Alive(), 3u);
  world.RunFor(std::chrono::seconds(12));
  EXPECT_EQ(world.Alive(), 5u);
}

TEST(Broods, TheyMarchToTheNearestStandardOfAnotherFaction) {
  Campus world;
  world.battlefield().field()->Hold(1, kConcordia);
  world.RunFor(std::chrono::seconds(4));
  for (const nanommo::Monster& small : world.Small()) {
    EXPECT_LT(small.x.metres(), 5.0f);
  }
  world.RunFor(std::chrono::seconds(9));
  std::vector<nanommo::Monster> there = world.Small();
  std::erase_if(there, [](const nanommo::Monster& monster) {
    return std::hypot(monster.x - kWolf, monster.z - 0.0f) >= 9.0f;
  });
  ASSERT_GE(there.size(), 3u);
  EXPECT_GT(std::hypot(there[0].x - there[1].x, there[0].z - there[1].z), 0.8f);
}

TEST(Broods, TheyAttackRivalsAndSpareTheirOwn) {
  Campus world;
  world.battlefield().field()->Hold(1, kConcordia);
  world.Join(1, Sworn(kConcordia, 19.0f));
  world.Join(2, Sworn(kFortuna, 21.0f));
  const int whole = world.players().at(1).health;
  world.RunFor(std::chrono::seconds(12));
  EXPECT_LT(world.players().at(2).health, whole);
  EXPECT_EQ(world.players().at(1).health, whole);
}

TEST(Broods, TheyFallWithTheirStandardAndOnceTheirTimeIsUp) {
  Campus world;
  nanommo::Field& field = *world.battlefield().field();
  field.Hold(1, kConcordia);
  world.RunFor(std::chrono::milliseconds(4100));
  ASSERT_EQ(world.Alive(), 3u);
  field.Hold(1, kFortuna);
  world.Step(kTick);
  EXPECT_EQ(world.Alive(), 0u);
  EXPECT_EQ(world.Small().size(), 3u);
  world.RunFor(nanommo::Field::kLies);
  EXPECT_EQ(world.Alive(), world.Small().size());

  field.Hold(1, 0);
  world.RunFor(std::chrono::seconds(10));
  EXPECT_TRUE(world.Small().empty());
  field.Hold(1, kConcordia);
  field.Hold(2, kConcordia);
  world.RunFor(std::chrono::seconds(9));
  EXPECT_EQ(world.Alive(), 10u);
  world.RunFor(std::chrono::seconds(26));
  EXPECT_EQ(world.Alive(), 4u);
  EXPECT_EQ(world.Small().size(), 10u);
}

TEST(Broods, TheirDeathGivesNoScoreAndNoStandard) {
  Campus world;
  nanommo::Field& field = *world.battlefield().field();
  field.Hold(1, kConcordia);
  world.RunFor(std::chrono::milliseconds(4100));
  field.units().view<nanommo::Monster, const nanommo::Spawned>().each(
      [](nanommo::Monster& small, const nanommo::Spawned&) {
        small.motion = nanommo::Motion::kDead;
      });
  world.RunFor(std::chrono::seconds(1));
  EXPECT_TRUE(world.battlefield().TakeCaptures().empty());
  EXPECT_TRUE(field.score().empty());
  EXPECT_EQ(field.Holder(1), kConcordia);
}

TEST(Broods, TheyStayOutOfTheBarriers) {
  Campus world;
  world.battlefield().field()->Hold(1, kConcordia);
  world.Join(1, Sworn(kFortuna, kWolf + 5.0f));
  for (int step = 0; step < 500; ++step) {
    world.Step(kTick);
    for (const nanommo::Monster& small : world.Small()) {
      for (const nanommo::Column& barrier : world.built().columns) {
        ASSERT_GE(barrier.Out(small.x.metres(), small.z.metres()),
                  barrier.radius);
      }
    }
  }
}
