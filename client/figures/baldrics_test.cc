#include "client/figures/baldrics.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include <raymath.h>
#include "gtest/gtest.h"

#include "client/figures/skin.h"
#include "client/figures/straps.h"

using nanommo::SkinCorner;
using nanommo::SkinSpot;
using nanommo::StrapPlace;
using nanommo::TautLoop;

namespace {

void AddBox(Vector3 middle, Vector3 half, unsigned char bone,
            std::vector<SkinSpot>& triangles) {
  const auto add = [&](float x, float y, float z) {
    triangles.push_back({.at = Vector3Add(middle, {x, y, z}),
                         .bones = {bone},
                         .weights = {1.0f}});
  };
  const auto [w, h, d] = half;
  for (const float side : {-1.0f, 1.0f}) {
    for (const float turn : {-1.0f, 1.0f}) {
      add(side * w, -h, -d);
      add(side * w, h, d);
      add(side * w, turn * h, -turn * d);
      add(-w, -h, side * d);
      add(w, h, side * d);
      add(turn * w, -turn * h, side * d);
      add(-w, side * h, -d);
      add(w, side * h, d);
      add(turn * w, side * h, -turn * d);
    }
  }
}

constexpr TautLoop kLevel = {
    .across = {0.0f, 1.0f, 0.0f}, .width = 0.1f, .off = 0.01f, .step = 0.1f};

TEST(TautRound, StaysOffTheSurfaceAllTheWayAround) {
  std::vector<SkinSpot> box;
  AddBox({}, {0.5f, 1.0f, 0.3f}, 2, box);
  const std::vector<StrapPlace> places = nanommo::TautRound(box, kLevel);
  ASSERT_GE(places.size(), 32u);
  for (std::size_t i = 0; i < places.size(); ++i) {
    const StrapPlace& place = places[i];
    const Vector3 at = place.spot.at;
    EXPECT_TRUE(std::abs(at.x) > 0.5f || std::abs(at.z) > 0.3f);
    EXPECT_NEAR(at.y, 0.0f, 1e-4f);
    EXPECT_GT(Vector3DotProduct(place.normal, at), 0.0f);
    EXPECT_LT(Vector3Distance(at, places[(i + 1) % places.size()].spot.at),
              0.13f);
    EXPECT_EQ(place.spot.bones[0], 2);
    EXPECT_NEAR(place.spot.weights[0], 1.0f, 1e-4f);
  }
}

TEST(TautRound, BridgesTheGapBetweenTwoThings) {
  std::vector<SkinSpot> boxes;
  AddBox({-0.4f, 0.0f, 0.0f}, {0.1f, 1.0f, 0.3f}, 1, boxes);
  AddBox({0.4f, 0.0f, 0.0f}, {0.1f, 1.0f, 0.3f}, 3, boxes);
  const std::vector<StrapPlace> places = nanommo::TautRound(boxes, kLevel);
  const auto over = std::ranges::find_if(places, [](const StrapPlace& place) {
    return std::abs(place.spot.at.x) < 0.06f && place.spot.at.z > 0.0f;
  });
  ASSERT_NE(over, places.end());
  EXPECT_NEAR(over->spot.at.z, 0.31f, 0.005f);
  EXPECT_NEAR(over->spot.weights[0] + over->spot.weights[1], 1.0f, 1e-4f);
}

TEST(TautRound, IsEmptyAwayFromTheTriangles) {
  std::vector<SkinSpot> box;
  AddBox({}, {0.5f, 1.0f, 0.3f}, 0, box);
  TautLoop loop = kLevel;
  loop.middle = {2.0f, 0.0f, 0.0f};
  EXPECT_TRUE(nanommo::TautRound(box, loop).empty());
  loop.middle = {0.0f, 3.0f, 0.0f};
  EXPECT_TRUE(nanommo::TautRound(box, loop).empty());
}

TEST(Baldric, GoesFromTheShoulderOfItsHandToTheOtherHip) {
  std::vector<SkinSpot> torso;
  AddBox({0.0f, 1.28f, 0.0f}, {0.17f, 0.36f, 0.11f}, 4, torso);
  const std::vector<SkinCorner> right = nanommo::BaldricRound(torso, -1.0f, 0);
  const std::vector<SkinCorner> left = nanommo::BaldricRound(torso, 1.0f, 1);
  ASSERT_FALSE(right.empty());
  ASSERT_FALSE(left.empty());
  const auto highest = [](const std::vector<SkinCorner>& strap) {
    return std::ranges::max(
               strap, {}, [](const SkinCorner& corner) { return corner.at.y; })
        .at;
  };
  EXPECT_LT(highest(right).x, -0.05f);
  EXPECT_GT(highest(left).x, 0.05f);
  const auto front = [](const std::vector<SkinCorner>& strap) {
    float reach = 0.0f;
    for (const SkinCorner& corner : strap) {
      if (std::abs(corner.at.y - 1.24f) < 0.05f) {
        reach = std::max(reach, corner.at.z);
      }
    }
    return reach;
  };
  EXPECT_GT(front(right), 0.115f);
  EXPECT_GT(front(left), front(right) + 0.004f);
}

}  // namespace
