#include "common/terrain/fort.h"

#include <cmath>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/world.h"
#include "common/terrain/ground.h"
#include "common/terrain/paths.h"
#include "common/terrain/storey_paths.h"
#include "common/terrain/terrain.h"

namespace {

using nanommo::Fort;
using nanommo::Place;
using nanommo::Position;
using nanommo::Terrain;

constexpr Fort kFort{.yard = {.middle = {.x = 40.0f, .z = -30.0f},
                              .half_wide = 20.0f,
                              .half_deep = 18.0f,
                              .ahead = {0.6f, 0.8f}},
                     .thick = 2.4f,
                     .tall = 8.0f,
                     .gate = 7.0f,
                     .lintel = 6.0f,
                     .tower = 4.0f,
                     .tower_tall = 11.0f,
                     .rise = 2.0f,
                     .deep = 14.0f,
                     .stairs = 9.0f,
                     .run = 5.0f};
constexpr float kFloor = 3.0f;

const Terrain& Land() {
  static const Terrain* const kLand = [] {
    const auto world = nanommo::ReadWorld(NANOMMO_CONTENT);
    nanommo::IslandShape shape = nanommo::PlainShape(*world);
    shape.pads.push_back({.x = kFort.yard.middle.x,
                          .z = kFort.yard.middle.z,
                          .radius = 42.0f,
                          .height = kFloor,
                          .fade = 4.0f});
    shape.storeys.push_back(nanommo::PlanOf(kFort, kFloor));
    return new Terrain(1, shape);
  }();
  return *kLand;
}

Position On(float aside, float along, int storey = 0) {
  const Place at = kFort.yard.At(aside, along);
  return {.x = at.x, .z = at.z, .storey = storey};
}

TEST(Fort, MeasuresFromTheEdgeOfItsYard) {
  const nanommo::TurnedBox& yard = kFort.yard;
  const auto [aside, along] = yard.From(yard.At(3.0f, -7.0f));
  EXPECT_NEAR(aside, 3.0f, 1e-4f);
  EXPECT_NEAR(along, -7.0f, 1e-4f);
  EXPECT_NEAR(yard.Away(yard.At(0.0f, 0.0f)), -18.0f, 1e-4f);
  EXPECT_NEAR(yard.Away(yard.At(-19.0f, 5.0f)), -1.0f, 1e-4f);
  EXPECT_NEAR(yard.Away(yard.At(5.0f, 20.0f)), 2.0f, 1e-4f);
  EXPECT_NEAR(yard.Away(yard.At(23.0f, -22.0f)), 5.0f, 1e-4f);
}

TEST(Fort, LeadsThroughItsGateAndUpItsStairs) {
  for (const float aside : {-3.0f, 0.0f, 3.0f}) {
    const Position outside = On(aside, 26.0f);
    const Position yard = On(aside, 8.0f);
    const Position platform = On(aside, -10.0f, Fort::kStorey);
    EXPECT_TRUE(nanommo::StraightWalk(Land(), outside, yard)) << aside;
    EXPECT_TRUE(nanommo::StraightWalk(Land(), yard, outside)) << aside;
    EXPECT_TRUE(nanommo::StraightWalk(Land(), yard, platform)) << aside;
    EXPECT_TRUE(nanommo::StraightWalk(Land(), platform, yard)) << aside;
  }
}

TEST(Fort, StopsAWalkerAtItsFrontAndItsPlatform) {
  for (const float aside : {-16.0f, -6.0f, 6.0f, 16.0f}) {
    EXPECT_FALSE(
        nanommo::StraightWalk(Land(), On(aside, 26.0f), On(aside, 8.0f)));
    EXPECT_FALSE(nanommo::StraightWalk(Land(), On(aside, 8.0f),
                                       On(aside, -10.0f, Fort::kStorey)));
    EXPECT_FALSE(nanommo::StraightWalk(Land(), On(aside, -10.0f, Fort::kStorey),
                                       On(aside, 8.0f)));
  }
}

TEST(Fort, IsLevelOnItsPlatform) {
  for (int across = -9; across <= 9; ++across) {
    for (int along = 0; along <= 6; ++along) {
      const Position at =
          On(2.0f * static_cast<float>(across),
             kFort.edge() - 0.5f - 2.0f * static_cast<float>(along),
             Fort::kStorey);
      EXPECT_FLOAT_EQ(Land().Height(at), kFloor + kFort.rise);
    }
  }
}

TEST(Fort, IsReachedByPathsFromOutside) {
  nanommo::Paths paths(Land());
  const Position to = On(-14.0f, -12.0f, Fort::kStorey);
  for (const Position& from :
       {On(0.0f, 30.0f), On(17.0f, 23.0f), On(-15.0f, 14.0f)}) {
    const std::vector<Position> route = paths.Route(Land(), from, to);
    ASSERT_FALSE(route.empty());
    EXPECT_EQ(route.back(), to);
    const std::vector<Position> back = paths.Route(Land(), to, from);
    ASSERT_FALSE(back.empty());
    EXPECT_EQ(back.back(), from);
  }
}

TEST(Fort, HidesItsYardBehindTheFrontWall) {
  const nanommo::WorldGround ground(Land());
  EXPECT_FALSE(ground.Sees(On(12.0f, 26.0f), On(12.0f, 8.0f)));
  EXPECT_TRUE(ground.Sees(On(0.0f, 26.0f), On(0.0f, 8.0f)));
  EXPECT_TRUE(ground.Sees(On(12.0f, 4.0f), On(12.0f, -8.0f, Fort::kStorey)));
}

}  // namespace
