#include "client/scenery/furniture.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <raylib.h>
#include "gtest/gtest.h"

#include "client/scenery/carpentry.h"
#include "client/scenery/shapes.h"
#include "common/content/furniture.h"

namespace {

using nanommo::BuiltParts;
using nanommo::Face;
using nanommo::Furniture;
using nanommo::HouseRoom;
using nanommo::WallOpening;
using Openings = std::array<std::vector<WallOpening>, 4>;

constexpr float kFloor = 0.3f;

struct Extent {
  Vector3 low{1e6f, 1e6f, 1e6f};
  Vector3 high{-1e6f, -1e6f, -1e6f};
};

Extent ExtentOf(const std::vector<Face>& faces) {
  Extent extent;
  for (const Face& face : faces) {
    for (const Vector3 at : {face.a, face.b, face.c}) {
      extent.low = {std::min(extent.low.x, at.x), std::min(extent.low.y, at.y),
                    std::min(extent.low.z, at.z)};
      extent.high = {std::max(extent.high.x, at.x),
                     std::max(extent.high.y, at.y),
                     std::max(extent.high.z, at.z)};
    }
  }
  return extent;
}

// Straight, with x and z of the faces as in the room.
std::vector<Face> Drawn(const HouseRoom& room, nanommo::world::Trade trade,
                        const Openings& openings = {}) {
  BuiltParts parts;
  const nanommo::Frame frame{.ahead = {0.0f, 0.0f, 1.0f}};
  nanommo::Carpenter carpenter(frame, 23, 0.0f, 0.0f, parts);
  AddFurniture(carpenter, room, openings,
               {.trade = trade,
                .wood = {120, 80, 50, 255},
                .cloth = {120, 40, 40, 255},
                .floor = kFloor});
  return parts.inside;
}

HouseRoom Room() { return {.half_x = 2.7f, .half_z = 2.4f, .door = 1.8f}; }

TEST(RoomFurniture, IsDrawnWhereBodiesWalkAroundIt) {
  for (int trade = 0; trade < nanommo::world::Trade_ARRAYSIZE; ++trade) {
    for (const uint32_t quirks : {3u, 4u, 9u}) {
      const auto own = static_cast<nanommo::world::Trade>(trade);
      for (const Furniture& piece : nanommo::FurnitureOf(Room(), own, quirks)) {
        HouseRoom room = Room();
        room.furniture = {piece};
        const std::vector<Face> faces = Drawn(room, own);
        ASSERT_FALSE(faces.empty());
        const auto [half_x, half_z] = piece.Half();
        const Extent extent = ExtentOf(faces);
        constexpr float kOver = 0.09f;
        EXPECT_GT(extent.low.x, piece.across - half_x - kOver);
        EXPECT_LT(extent.high.x, piece.across + half_x + kOver);
        EXPECT_GT(extent.low.z, piece.ahead - half_z - kOver);
        EXPECT_LT(extent.high.z, piece.ahead + half_z + kOver);
        EXPECT_GT(extent.low.y, kFloor - 0.005f);
      }
    }
  }
}

TEST(RoomFurniture, EndsUnderAWindow) {
  HouseRoom room = Room();
  room.furniture = {{.kind = Furniture::Kind::kShelf,
                     .wall = Furniture::Wall::kBack,
                     .across = 1.0f,
                     .ahead = -2.0f,
                     .half_wide = 0.6f,
                     .half_deep = 0.16f,
                     .high = 1.95f}};
  const auto high = [&](float left, float right) {
    Openings openings;
    openings[2].push_back(
        {.hole = {.left = left, .right = right, .low = 1.3f, .high = 2.1f}});
    return ExtentOf(Drawn(room, nanommo::world::TRADE_BOOT, openings)).high.y;
  };
  EXPECT_GT(high(0.0f, 1.0f), kFloor + 1.9f);
  EXPECT_LT(high(-1.4f, -0.6f), 1.3f + 0.35f);
}

}  // namespace
