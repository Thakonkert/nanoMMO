#include "server/world/bodies.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <vector>

#include "gtest/gtest.h"

#include "server/testing/test_content.h"
#include "server/world/monsters.h"
#include "server/world/units.h"
#include "server/world/walking.h"
#include "server/world/world.h"

namespace {

constexpr std::chrono::milliseconds kTick{50};

float Apart(const nanommo::World& world, uint32_t a, uint32_t b) {
  return nanommo::DistanceBetween(nanommo::At(world.players().at(a)),
                                  nanommo::At(world.players().at(b)));
}

void Step(
    nanommo::World& world, int ticks,
    const std::function<void()>& each = [] {}) {
  for (int tick = 0; tick < ticks; ++tick) {
    world.Step(kTick);
    each();
  }
}

void Head(nanommo::World& world, uint32_t id, float x, float z) {
  world.SetInput(id, x, z, true, false);
}

TEST(Bodies, TwoWhoMeetPassEachOtherAtTheirSpeed) {
  nanommo::World world;
  world.Join(1, {.x = 0.0f, .z = -5.0f});
  world.Join(2, {.x = 0.0f, .z = 5.0f});
  Head(world, 1, 0.0f, 1.0f);
  Head(world, 2, 0.0f, -1.0f);
  float closest = std::numeric_limits<float>::max();
  Step(world, 40, [&] { closest = std::min(closest, Apart(world, 1, 2)); });

  EXPECT_GT(closest, 0.55f);
  EXPECT_GT(world.players().at(1).z, 4.7f);
  EXPECT_LT(world.players().at(2).z, -4.7f);
  EXPECT_LT(std::abs(world.players().at(1).x.metres()), 1.0f);
}

TEST(Bodies, AWalkerGoesRoundOneWhoStandsAndDoesNotMoveThem) {
  nanommo::World world;
  world.Join(2, {.x = 0.0f, .z = 0.0f});
  Step(world, 20);
  world.Join(1, {.x = 0.0f, .z = -5.0f});
  Head(world, 1, 0.0f, 1.0f);
  float closest = std::numeric_limits<float>::max();
  Step(world, 40, [&] { closest = std::min(closest, Apart(world, 1, 2)); });

  EXPECT_GT(closest, 0.4f);
  EXPECT_GT(world.players().at(1).z, 4.7f);
  EXPECT_EQ(world.players().at(2).x, 0.0f);
  EXPECT_EQ(world.players().at(2).z, 0.0f);
}

TEST(Bodies, RunnersInOneLineComeApart) {
  nanommo::World world;
  for (uint32_t id = 1; id <= 4; ++id) {
    world.Join(id, {.x = 0.0f, .z = -8.0f});
    Head(world, id, 0.0f, 1.0f);
  }
  Step(world, 40);
  for (uint32_t a = 1; a <= 4; ++a) {
    for (uint32_t b = a + 1; b <= 4; ++b) {
      EXPECT_GT(Apart(world, a, b), 0.5f) << a << ", " << b;
    }
  }
}

TEST(Bodies, TheNewcomerMakesRoomForWhoStoodThere) {
  nanommo::World world;
  world.Join(1, {.x = 0.0f, .z = 0.0f});
  Step(world, 20);
  world.Join(2, {.x = 0.1f, .z = 0.0f});
  Step(world, 40);

  EXPECT_EQ(world.players().at(1).x, 0.0f);
  EXPECT_NEAR(Apart(world, 1, 2), nanommo::kRoomOnFoot, 0.05f);
  const nanommo::Coordinate rests = world.players().at(2).x;
  Step(world, 20);
  EXPECT_EQ(world.players().at(2).x, rests);
}

TEST(Bodies, ManyInOnePlaceStandCloserAndComeToRest) {
  constexpr uint32_t kMany = 40;
  nanommo::World world;
  for (uint32_t id = 1; id <= kMany; ++id) {
    world.Join(id, {.x = 0.0f, .z = 0.0f});
  }
  Step(world, 200);
  float nearest = std::numeric_limits<float>::max();
  float farthest = 0.0f;
  for (uint32_t a = 1; a <= kMany; ++a) {
    farthest = std::max(farthest, std::hypot(world.players().at(a).x.metres(),
                                             world.players().at(a).z.metres()));
    for (uint32_t b = a + 1; b <= kMany; ++b) {
      nearest = std::min(nearest, Apart(world, a, b));
    }
  }
  EXPECT_GT(nearest, 0.3f);
  EXPECT_LT(nearest, 0.8f);
  EXPECT_LT(farthest, 3.0f);

  std::vector<nanommo::Position> before;
  for (uint32_t id = 1; id <= kMany; ++id) {
    before.push_back(nanommo::At(world.players().at(id)));
  }
  Step(world, 20);
  for (uint32_t id = 1; id <= kMany; ++id) {
    EXPECT_LT(nanommo::DistanceBetween(before[id - 1],
                                       nanommo::At(world.players().at(id))),
              0.1f);
  }
}

TEST(Bodies, FightersInOnePlaceComeApartAndTheIdleOneStays) {
  constexpr uint32_t kIdle = 1;
  constexpr uint32_t kFighters = 6;
  nanommo::World world;
  world.Join(kIdle, {.x = 0.0f, .z = 0.0f});
  Step(world, 20);
  for (uint32_t id = 2; id <= kIdle + kFighters; ++id) {
    world.Join(id, {.x = 0.1f * static_cast<float>(id), .z = 0.1f});
    world.SetInput(id, 0.0f, 0.0f, false, true);
    Step(world, 2);
  }
  Step(world, 60);

  EXPECT_EQ(world.players().at(kIdle).x, 0.0f);
  EXPECT_EQ(world.players().at(kIdle).z, 0.0f);
  for (uint32_t a = 1; a <= kIdle + kFighters; ++a) {
    for (uint32_t b = a + 1; b <= kIdle + kFighters; ++b) {
      EXPECT_GT(Apart(world, a, b), 0.65f) << a << ", " << b;
    }
  }
}

TEST(Bodies, TheSharesOfTwoAddUpToTheWay) {
  const auto way = [](nanommo::Body own, nanommo::Body other) {
    nanommo::Bodies bodies;
    own.id = 1;
    other.id = 2;
    other.at.x = 0.5f;
    bodies.Fill({own, other});
    return -bodies.Aside(own).x;
  };
  const float whole = way({}, {.stood = 1.0f});
  EXPECT_GT(whole, 0.0f);
  EXPECT_EQ(way({.stood = 1.0f}, {}), 0.0f);
  const float stays = way({.stood = 1.0f, .fights = true}, {});
  EXPECT_GT(stays, 0.0f);
  EXPECT_LT(stays, 0.5f * whole);
  EXPECT_NEAR(stays + way({}, {.stood = 1.0f, .fights = true}), whole, 1e-5f);
  EXPECT_NEAR(way({}, {}), 0.5f * whole, 1e-5f);
}

TEST(Bodies, ARunThroughManyKeepsItsSpeed) {
  nanommo::World world;
  uint32_t id = 1;
  for (int x = -3; x <= 3; ++x) {
    for (int z = -3; z <= 3; ++z) {
      world.Join(++id, {.x = 0.5f * static_cast<float>(x),
                        .z = 0.5f * static_cast<float>(z)});
    }
  }
  world.Join(1, {.x = 0.2f, .z = -5.0f});
  Head(world, 1, 0.0f, 1.0f);
  Step(world, 36);
  EXPECT_GT(world.players().at(1).z, 3.0f);
}

TEST(Bodies, RidersTakeMoreRoomAndFloorsKeepBodiesApart) {
  const auto pushed = [](nanommo::Body own, nanommo::Body other) {
    nanommo::Bodies bodies;
    own.id = 1;
    other.id = 2;
    bodies.Fill({own, other});
    const nanommo::Place way = bodies.Aside(own);
    return std::hypot(way.x, way.z);
  };
  const nanommo::Body near{.at = {.x = 1.0f}};
  EXPECT_EQ(pushed({}, near), 0.0f);
  EXPECT_GT(pushed({.room = nanommo::kRoomOfRider}, near), 0.0f);
  EXPECT_GT(pushed({}, {.at = {.x = 0.3f}}), 0.0f);
  EXPECT_EQ(pushed({}, {.at = {.x = 0.3f, .storey = 1}}), 0.0f);
  EXPECT_EQ(pushed({}, {.at = {.x = 0.3f, .height = 2.0f}}), 0.0f);
}

uint32_t SpawnLarge(nanommo::World& world, float x, float z) {
  nanommo::Monster large =
      nanommo::MonsterOf(nanommo::testing::Skeleton(), x, z);
  large.girth = 2.4f;
  large.sight = 0.0f;
  large.wander = 0.0f;
  return world.Spawn(large);
}

TEST(Bodies, WhoStopsInALargeMonsterMovesOutOfIt) {
  nanommo::World world;
  const uint32_t id = SpawnLarge(world, 0.0f, 0.0f);
  world.Join(1, {.x = 0.0f, .z = -6.0f});
  Step(world, 1);
  const auto apart = [&] {
    return nanommo::DistanceBetween(nanommo::At(world.players().at(1)),
                                    nanommo::At(world.monsters().at(id)));
  };
  Head(world, 1, 0.0f, 1.0f);
  float closest = std::numeric_limits<float>::max();
  Step(world, 100, [&] {
    closest = std::min(closest, apart());
    if (closest < 1.6f) {
      world.SetInput(1, 0.0f, 0.0f, false, false);
    }
  });

  EXPECT_LT(closest, 1.6f);
  EXPECT_NEAR(apart(), 2.4f, 0.1f);
}

TEST(Bodies, LargeMonstersMoveTheirOwnFloorAlone) {
  const nanommo::Body own{.id = 1, .at = {.x = 1.0f, .z = 0.0f}};
  const std::vector<nanommo::LargeBody> here = {{.at = {}, .girth = 2.4f}};
  const std::vector<nanommo::LargeBody> above = {
      {.at = {.storey = 1}, .girth = 2.4f}};
  EXPECT_NEAR(nanommo::OutOf(here, own).x, 1.4f, 0.01f);
  EXPECT_EQ(nanommo::OutOf(above, own).x, 0.0f);
}

}  // namespace
