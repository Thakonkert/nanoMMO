#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "absl/status/status.h"
#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/terrain/coordinate.h"
#include "common/terrain/ground.h"
#include "common/terrain/lands.h"
#include "common/terrain/place.h"
#include "common/terrain/tiles.h"
#include "server/net/held_players.h"
#include "server/storage/players.h"
#include "server/world/copies.h"
#include "server/world/units.h"
#include "server/world/world.h"

namespace nanommo {
namespace {

constexpr std::chrono::milliseconds kTick(50);
constexpr uint32_t kAlice = 7;
constexpr uint32_t kBob = 8;

const Content& Files() {
  static const Content files = *ReadContent(NANOMMO_CONTENT);
  return files;
}

std::vector<int> JoinedOnes() {
  std::vector<int> joined;
  for (int land = 0; land < std::ssize(Lands()); ++land) {
    if (Lands()[land].joined) {
      joined.push_back(land);
    }
  }
  return joined;
}

int CountIn(const Copy& copy, int land, const auto& units) {
  return static_cast<int>(std::ranges::count_if(units, [&](const auto& entry) {
    return copy.LandAt(At(entry.second)) == land;
  }));
}

Player Saved(const Progress& progress) {
  return {.name = "alice",
          .x = progress.x,
          .z = progress.z,
          .land = progress.land,
          .health = progress.health};
}

// As the server has a player in between, see Server::Join().
Player InTheWorld(Player saved) {
  MoveTo(saved, InWorld(saved.land, At(saved)));
  return saved;
}

class JoinedCopiesTest : public ::testing::Test {
 protected:
  void SetUp() override {
    Files();
    JoinLands(true);
  }
  void TearDown() override { JoinLands(false); }
};

TEST_F(JoinedCopiesTest, HoldTheLandsOfTheContinentInOneCopy) {
  const Copies copies(1, Files());

  ASSERT_EQ(copies.all().size(), 1u);
  const Copy& copy = copies.all().begin()->second;
  ASSERT_EQ(JoinedOnes().size(), 3u);
  for (int land = 0; land < std::ssize(Lands()); ++land) {
    EXPECT_EQ(copy.Has(land), Lands()[land].joined) << Lands()[land].name;
  }
  for (const int land : JoinedOnes()) {
    EXPECT_GT(CountIn(copy, land, copy.world.monsters()), 10)
        << Lands()[land].name;
    EXPECT_GT(CountIn(copy, land, copy.world.townsfolk().all()), 0)
        << Lands()[land].name;
  }
}

TEST_F(JoinedCopiesTest, HaveAsManyMonstersInALandAsTheLandAlone) {
  const Copies joined(1, Files());
  const Copy& all = joined.all().begin()->second;
  std::vector<int> together;
  for (const int land : JoinedOnes()) {
    together.push_back(CountIn(all, land, all.world.monsters()));
  }
  const std::vector<int> lands = JoinedOnes();
  JoinLands(false);
  const Copies apart(1, Files());
  for (std::size_t k = 0; k < lands.size(); ++k) {
    const auto alone = std::ranges::find_if(
        apart.all(),
        [&](const auto& entry) { return entry.second.land == lands[k]; });
    const auto count = static_cast<int>(alone->second.world.monsters().size());
    EXPECT_NEAR(together[k], count, 0.15 * count) << Lands()[lands[k]].name;
  }
}

TEST_F(JoinedCopiesTest, TakeAPlayerThroughAGateBetweenTheLands) {
  Copies copies(1, Files());
  const int ashlands = LandNamed("Ashlands");
  const Gate* gate = GateBetween(0, ashlands);
  ASSERT_NE(gate, nullptr);
  copies.Join(kBob, {.name = "bob", .land = 0});
  Player alice{.name = "alice", .land = 0, .experience = 1};
  MoveTo(alice, PositionOf(gate->place));
  copies.Join(kAlice, alice);

  ASSERT_TRUE(copies.GoThrough(kAlice, static_cast<uint32_t>(ashlands)).ok());
  EXPECT_EQ(copies.Of(kAlice), copies.Of(kBob));
  copies.Step(kTick);
  const Player& there = copies.PlayerOf(kAlice);
  EXPECT_EQ(there.land, ashlands);
  EXPECT_LT(DistanceBetween(At(there), PositionOf(Twin(*gate).place)), 6.0f);
}

TEST_F(JoinedCopiesTest, OpenAGateOnceThePlayerHasBeenToTheLandBehind) {
  Copies copies(1, Files());
  const int ashlands = LandNamed("Ashlands");
  const Gate& gate = *GateBetween(0, ashlands);
  Player alice{.name = "alice", .land = 0};
  MoveTo(alice, PositionOf(gate.place));
  copies.Join(kAlice, alice);
  World& world = *copies.WorldOf(kAlice);
  EXPECT_EQ(copies.GoThrough(kAlice, static_cast<uint32_t>(ashlands)).code(),
            absl::StatusCode::kFailedPrecondition);
  EXPECT_EQ(copies.PlayerOf(kAlice).land, 0);
  const uint32_t revision = copies.PlayerOf(kAlice).quests_revision;

  ASSERT_TRUE(
      world.Teleport(kAlice, PositionOf(Lands()[ashlands].middle)).ok());
  copies.Step(kTick);
  ASSERT_EQ(copies.PlayerOf(kAlice).land, ashlands);
  EXPECT_EQ(copies.PlayerOf(kAlice).quests_revision, revision + 1);
  EXPECT_EQ(copies.TakeNotices().size(), 1u);
  ASSERT_TRUE(world.Teleport(kAlice, PositionOf(gate.place)).ok());
  copies.Step(kTick);
  EXPECT_EQ(copies.PlayerOf(kAlice).quests_revision, revision + 1);
  EXPECT_TRUE(copies.TakeNotices().empty());
  EXPECT_TRUE(copies.GoThrough(kAlice, static_cast<uint32_t>(ashlands)).ok());
}

TEST_F(JoinedCopiesTest, OpenAllGatesForACharacterFromBeforeTheLandsWereOne) {
  Copies copies(1, Files());
  copies.Join(kAlice, {.name = "alice", .land = 0, .experience = 1});
  copies.Join(kBob, {.name = "bob", .land = 0});
  for (const int land : JoinedOnes()) {
    const std::string flag = ReachedFlag(Lands()[land]);
    EXPECT_TRUE(copies.PlayerOf(kAlice).flags.contains(flag)) << flag;
    EXPECT_EQ(copies.PlayerOf(kBob).flags.contains(flag), land == 0) << flag;
  }
  // Bob gains experience and comes back.
  Player bob = copies.PlayerOf(kBob);
  bob.experience = 100;
  copies.Leave(kBob);
  copies.Join(kBob, bob);
  EXPECT_FALSE(copies.PlayerOf(kBob).flags.contains(
      ReachedFlag(Lands()[LandNamed("Ashlands")])));
}

TEST_F(JoinedCopiesTest, TakeAPlayerToTheCryptAndBack) {
  Copies copies(1, Files());
  const int crypt = LandNamed("Crypt");
  const Gate& way = Twin(WayOut(crypt));
  ASSERT_TRUE(Lands()[way.land].joined);
  Player alice{.name = "alice", .land = way.land};
  MoveTo(alice, PositionOf(way.place));
  copies.Join(kAlice, alice);
  copies.Join(kBob, {.name = "bob", .land = 0});
  ASSERT_EQ(copies.Of(kAlice), copies.Of(kBob));

  ASSERT_TRUE(copies.GoThrough(kAlice, static_cast<uint32_t>(crypt)).ok());
  EXPECT_EQ(copies.Of(kAlice)->land, crypt);
  EXPECT_EQ(copies.PlayerOf(kAlice).land, crypt);
  // The way out of a dungeon is what a save of someone in there says.
  const Progress inside = ProgressOf(copies.PlayerOf(kAlice), nullptr);
  EXPECT_EQ(inside.land, way.land);

  const Place back = WayOut(crypt).place;
  ASSERT_TRUE(copies.WorldOf(kAlice)->Teleport(kAlice, PositionOf(back)).ok());
  ASSERT_TRUE(copies.GoThrough(kAlice, static_cast<uint32_t>(way.land)).ok());
  EXPECT_EQ(copies.Of(kAlice), copies.Of(kBob));
  EXPECT_EQ(copies.PlayerOf(kAlice).land, way.land);
  EXPECT_LT(DistanceBetween(At(copies.PlayerOf(kAlice)), PositionOf(way.place)),
            6.0f);
}

TEST_F(JoinedCopiesTest, WakeAPlayerWhereTheOtherServerSavedThem) {
  Copies joined(1, Files());
  const std::vector<int> lands = JoinedOnes();
  JoinLands(false);
  Copies apart(1, Files());
  const auto wake = [](Copies& copies, bool together, const Progress& saved) {
    JoinLands(together);
    copies.Join(kAlice, InTheWorld(Saved(saved)));
    const Progress again = ProgressOf(copies.PlayerOf(kAlice), nullptr);
    copies.Leave(kAlice);
    return again;
  };
  for (const int land : lands) {
    for (const Place spot :
         {Place{.x = 1.5f, .z = 2.25f}, Place{.x = -9.123f, .z = 8.004f}}) {
      const Progress first = wake(
          apart, false, {.x = spot.x, .z = spot.z, .health = 50, .land = land});
      const Progress second = wake(joined, true, first);
      const Progress third = wake(apart, false, second);
      EXPECT_EQ(first.land, land);
      for (const Progress& progress : {second, third}) {
        EXPECT_EQ(progress.land, land) << Lands()[land].name;
        EXPECT_EQ(progress.x, first.x) << Lands()[land].name;
        EXPECT_EQ(progress.z, first.z) << Lands()[land].name;
        EXPECT_EQ(progress.health, first.health) << Lands()[land].name;
      }
    }
  }
}

TEST_F(JoinedCopiesTest, SaveTheDeadInTheMiddleOfTheirLand) {
  for (const int land : JoinedOnes()) {
    Player dead{.name = "alice", .land = land};
    MoveTo(dead, InWorld(land, {.x = 20.0f, .z = -30.0f}));
    dead.motion = Motion::kDead;
    const Progress saved = ProgressOf(dead, nullptr);
    EXPECT_EQ(saved.land, land);
    EXPECT_EQ(saved.x, Coordinate());
    EXPECT_EQ(saved.z, Coordinate());
  }
}

TEST_F(JoinedCopiesTest, FindALandForSomeoneFromTheBattle) {
  Copies copies(1, Files());
  copies.Join(kAlice, {.name = "alice", .x = 3.0f, .land = BattleLand()});
  EXPECT_EQ(copies.PlayerOf(kAlice).land, 0);
}

TEST_F(JoinedCopiesTest, CountAPlayerInTheLandThatTheyWalkTo) {
  Copies copies(1, Files());
  const int meadows = 0;
  copies.Join(kAlice, {.name = "alice", .land = meadows});
  World& world = *copies.WorldOf(kAlice);
  for (const int land : JoinedOnes()) {
    ASSERT_TRUE(world.Teleport(kAlice, PositionOf(Lands()[land].middle)).ok());
    copies.Step(kTick);
    EXPECT_EQ(copies.PlayerOf(kAlice).land, land);
    EXPECT_EQ(copies.Of(kAlice)->LandAt(At(copies.PlayerOf(kAlice))), land);
  }
}

}  // namespace
}  // namespace nanommo
