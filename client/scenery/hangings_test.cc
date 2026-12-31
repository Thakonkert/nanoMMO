#include "client/scenery/hangings.h"

#include <algorithm>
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
using nanommo::Home;
using nanommo::HouseRoom;
using nanommo::RoomStyle;
using nanommo::WallOpening;

constexpr float kFloor = 0.3f;
constexpr int kBack = 2;

HouseRoom Room() { return {.half_x = 2.7f, .half_z = 2.4f}; }

RoomStyle StyleOf(Home home) {
  return {.home = home,
          .wood = {120, 80, 50, 255},
          .cloth = {120, 40, 40, 255},
          .floor = kFloor};
}

template <typename Hang>
std::vector<Face> Drawn(const Hang& hang) {
  BuiltParts parts;
  const nanommo::Frame frame{.ahead = {0.0f, 0.0f, 1.0f}};
  nanommo::Carpenter carpenter(frame, 23, 0.0f, 0.0f, parts);
  hang(carpenter);
  return parts.inside;
}

std::vector<Face> OnBackWall(const HouseRoom& room, Home home,
                             const std::vector<WallOpening>& openings) {
  return Drawn([&](nanommo::Carpenter& carpenter) {
    HangOnWall(carpenter, room, kBack, openings, StyleOf(home));
  });
}

// Whether a corner of a face has an x between two places.
bool Reaches(const std::vector<Face>& faces, float from, float to) {
  return std::ranges::any_of(faces, [&](const Face& face) {
    return std::ranges::any_of(
        std::vector<Vector3>{face.a, face.b, face.c},
        [&](Vector3 at) { return at.x > from && at.x < to; });
  });
}

TEST(Hangings, KeepOffAWindow) {
  for (int home = 0; home <= static_cast<int>(Home::kStore); ++home) {
    // From x = 0.4 to 1.2, since `u` runs the other way on this wall.
    const std::vector<Face> faces = OnBackWall(
        Room(), static_cast<Home>(home),
        {{.hole = {.left = -1.2f, .right = -0.4f, .low = 1.1f, .high = 2.1f}}});
    EXPECT_TRUE(Reaches(faces, -2.4f, 0.2f));
    EXPECT_FALSE(Reaches(faces, 0.4f, 1.2f));
  }
}

TEST(Hangings, KeepOffAPieceThatIsTall) {
  HouseRoom room = Room();
  room.furniture = {{.kind = Furniture::Kind::kWardrobe,
                     .wall = Furniture::Wall::kBack,
                     .across = -1.0f,
                     .ahead = -1.98f,
                     .half_wide = 0.6f,
                     .half_deep = 0.25f,
                     .high = 1.95f}};
  EXPECT_FALSE(Reaches(OnBackWall(room, Home::kParlor, {}), -1.6f, -0.4f));
  room.furniture[0].high = 0.8f;
  EXPECT_TRUE(Reaches(OnBackWall(room, Home::kParlor, {}), -1.6f, -0.4f));
}

TEST(Hangings, StayAtTheirWall) {
  for (int home = 0; home <= static_cast<int>(Home::kStore); ++home) {
    for (const Face& face : OnBackWall(Room(), static_cast<Home>(home), {})) {
      for (const Vector3 at : {face.a, face.b, face.c}) {
        EXPECT_GT(at.z, -2.4f + HouseRoom::kWall - 0.02f);
        EXPECT_LT(at.z, -2.4f + HouseRoom::kWall + 0.26f);
        EXPECT_GT(at.y, kFloor + 0.6f);
        EXPECT_LT(at.y, kFloor + 2.1f);
      }
    }
  }
}

TEST(Curtains, HangBesideWindowsAndNotAtDoors) {
  const auto curtains = [](const WallOpening& opening) {
    return Drawn([&](nanommo::Carpenter& carpenter) {
      HangCurtains(carpenter, Room(), kBack, {opening},
                   StyleOf(Home::kCottage));
    });
  };
  const std::vector<Face> window = curtains(
      {.hole = {.left = -0.4f, .right = 0.4f, .low = 1.1f, .high = 2.1f}});
  EXPECT_TRUE(Reaches(window, -0.6f, -0.4f));
  EXPECT_TRUE(Reaches(window, 0.4f, 0.6f));
  EXPECT_TRUE(curtains({.hole = {.left = -0.45f,
                                 .right = 0.45f,
                                 .low = kFloor,
                                 .high = 2.1f}})
                  .empty());
}

}  // namespace
