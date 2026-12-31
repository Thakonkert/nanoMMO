#include "server/world/delve.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/world.h"
#include "common/terrain/lands.h"
#include "server/world/copies.h"
#include "server/world/monsters.h"
#include "server/world/world.h"

namespace nanommo {
namespace {

constexpr std::chrono::milliseconds kTick(50);
constexpr uint32_t kAda = 1;
constexpr uint32_t kBen = 2;

const Content& Game() {
  static const auto* const content = new Content(*ReadContent(NANOMMO_CONTENT));
  return *content;
}

class DelveTest : public testing::Test {
 protected:
  DelveTest() : land_(LandNamed("Crypt")), copies_(1, Game()) {
    const Gate& way = Twin(WayOut(land_));
    for (const uint32_t id : {kAda, kBen}) {
      Player player{.name = id == kAda ? "ada" : "ben", .land = way.land};
      MoveTo(player, PositionOf(way.place));
      copies_.Join(id, std::move(player));
      const std::vector<uint32_t> party{kAda, kBen};
      EXPECT_TRUE(
          copies_.GoThrough(id, static_cast<uint32_t>(land_), party).ok());
      copies_.WorldOf(id)->Shield(id);
    }
  }

  World& crypt() { return *copies_.WorldOf(kAda); }
  const dungeon::Stage& stage() { return *crypt().delve().stage(); }

  void Go(float x, float z, uint32_t id = kAda) {
    ASSERT_TRUE(crypt().Teleport(id, PositionOf({.x = x, .z = z})).ok());
  }

  absl::Status Use(int device) {
    const dungeon::Device& at = stage().devices(device - 1);
    Go(at.x(), at.z() + 1.8f);
    return crypt().delve().Use(kAda, static_cast<uint32_t>(device));
  }

  void Talk() {
    for (const auto& [id, npc] : crypt().townsfolk().all()) {
      if (npc.kind == stage().meet()) {
        Go(npc.x.metres(), npc.z.metres() + 1.5f);
        crypt().townsfolk().Attend(kAda, id);
        break;
      }
    }
    copies_.Step(kTick);
  }

  void UseAll() {
    const int devices = stage().devices_size();
    for (int device = 1; device <= devices; ++device) {
      ASSERT_TRUE(Use(device).ok());
    }
    copies_.Step(kTick);
  }

  bool Passes(float from_z, float to_z) {
    return crypt().Reaches(PositionOf({.x = 0.0f, .z = from_z}),
                           PositionOf({.x = 0.0f, .z = to_z}), 10.0f);
  }

  int land_;
  Copies copies_;
};

TEST_F(DelveTest, TheSextonOpensTheFirstDoor) {
  EXPECT_FALSE(Passes(-4.0f, -8.0f));
  EXPECT_EQ(crypt().delve().Shown()->cleared(), 0u);
  Talk();
  EXPECT_EQ(crypt().delve().cleared(), 1);
  EXPECT_TRUE(Passes(-4.0f, -8.0f));
  EXPECT_FALSE(Passes(-86.8f, -90.8f));
}

TEST_F(DelveTest, TheBraziersOpenTheWayToTheBellsInAnyOrder) {
  Talk();
  ASSERT_EQ(stage().devices_size(), 4);
  EXPECT_TRUE(Use(3).ok());
  EXPECT_EQ(crypt().delve().Shown()->lit(), 4u);
  EXPECT_EQ(Use(3).message(), "That's done already.");
  EXPECT_EQ(crypt().delve().Use(kAda, 1).message(),
            "You're too far away for that.");
  EXPECT_EQ(crypt().delve().Use(kAda, 5).message(),
            "There's no use for that now.");
  for (const int device : {1, 4, 2}) {
    EXPECT_TRUE(Use(device).ok());
  }
  copies_.Step(kTick);
  EXPECT_EQ(crypt().delve().cleared(), 2);
  EXPECT_TRUE(Passes(-86.8f, -90.8f));
}

TEST_F(DelveTest, ABellOutOfOrderStartsOverAndWakesTheDead) {
  Talk();
  UseAll();
  crypt().delve().Kill(stage().kill());
  copies_.Step(kTick);
  ASSERT_EQ(crypt().delve().cleared(), 3);
  EXPECT_FALSE(Passes(-113.2f, -117.2f));

  EXPECT_TRUE(Use(1).ok());
  EXPECT_TRUE(Use(2).ok());
  EXPECT_EQ(crypt().delve().Shown()->lit(), 3u);
  const std::size_t before = crypt().monsters().size();
  EXPECT_TRUE(Use(4).ok());
  copies_.Step(kTick);
  EXPECT_EQ(crypt().delve().Shown()->lit(), 0u);
  EXPECT_EQ(crypt().delve().Shown()->uses(), 7u);
  EXPECT_EQ(crypt().monsters().size(), before + stage().woken());

  UseAll();
  EXPECT_EQ(crypt().delve().cleared(), 4);
  EXPECT_TRUE(Passes(-113.2f, -117.2f));
}

TEST_F(DelveTest, ABossGrowsWithThePlayersInside) {
  Talk();
  UseAll();
  const uint32_t ringer = stage().kill();
  const auto boss = std::ranges::find_if(
      crypt().monsters(),
      [&](const auto& unit) { return unit.second.kind == ringer; });
  ASSERT_NE(boss, crypt().monsters().end());
  EXPECT_EQ(
      boss->second.max_health,
      static_cast<int>(
          static_cast<float>(Game().monsters.kinds.at(ringer).max_health()) *
          (1.0f + stage().per_player())));
  EXPECT_EQ(boss->second.health, boss->second.max_health);
}

TEST_F(DelveTest, ClearedRoomsStayClear) {
  for (const auto& [id, monster] : crypt().monsters()) {
    EXPECT_GE(monster.respawn_time, World::kRoomStaysClear);
  }
}

TEST_F(DelveTest, TheKingIsTheLastStage) {
  Talk();
  UseAll();
  crypt().delve().Kill(stage().kill());
  copies_.Step(kTick);
  UseAll();
  crypt().delve().Kill(stage().kill());
  copies_.Step(kTick);
  EXPECT_EQ(crypt().delve().stage(), nullptr);
  EXPECT_EQ(crypt().delve().cleared(), 5);
  EXPECT_FALSE(crypt().delve().Use(kAda, 1).ok());
}

}  // namespace
}  // namespace nanommo
