#include "client/scenery/towers.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>
#include <vector>

#include <raymath.h>

#include "client/render/triangles.h"

namespace nanommo {

namespace {

// In meters. The claws of a tower hold its vortex, see VortexOver().
constexpr Vector3 kStep{3.6f, 0.35f, 3.6f};
constexpr Vector3 kBase{2.7f, 0.5f, 2.7f};
constexpr float kSunk = 0.1f;
// From the foot up, with a ledge on each.
constexpr std::array<Vector3, 3> kCourses{Vector3{2.15f, 1.3f, 2.15f},
                                          Vector3{1.9f, 1.25f, 1.9f},
                                          Vector3{1.7f, 1.2f, 1.7f}};
constexpr float kLedge = 0.12f;
constexpr Vector3 kCap{2.4f, 0.4f, 2.4f};
// One at each corner of the cap, stone on stone, with how far out each is.
struct Stone {
  Vector3 size;
  float out;
  Shape shape;
};
constexpr std::array<Stone, 3> kClaw{
    Stone{{0.55f, 0.6f, 0.55f}, 1.3f, Shape::kBox},
    Stone{{0.42f, 0.6f, 0.42f}, 1.5f, Shape::kBox},
    Stone{{0.34f, 0.85f, 0.34f}, 1.35f, Shape::kSpire}};
constexpr Vector3 kCrystal{0.42f, 1.15f, 0.42f};
constexpr float kCrystalGlow = 0.35f;
// A banner on each side, from under the cap.
constexpr Vector3 kBanner{0.95f, 2.3f, 0.06f};
constexpr Vector3 kRod{1.3f, 0.1f, 0.12f};
// Of the lowest course, in meters. The rest of it comes off.
constexpr float kStump = 1.0f;
// Broken stones on a stump, from the middle of its top.
constexpr std::array<Cube, 3> kBroken{
    Cube{.position = {-0.5f, 0.0f, 0.45f}, .size = {0.95f, 0.44f, 0.85f}},
    Cube{.position = {0.55f, 0.0f, 0.6f}, .size = {0.8f, 0.24f, 0.7f}},
    Cube{.position = {0.3f, 0.0f, -0.6f}, .size = {1.1f, 0.32f, 0.65f}}};
// In percent of the health, by corner.
constexpr std::array<uint32_t, 4> kTips{75, 55, 65, 45};
constexpr std::array<uint32_t, 4> kMiddles{35, 0, 25, 0};
constexpr std::array<uint32_t, 4> kCrystals{50, 0, 30, 0};
// Of a course's width. The joints of a layer aren't over those below.
constexpr float kJoint = 0.42f;
// Those of the courses and the cap come first.
constexpr int kCourseStones = 4 + 8 + 8 + 4;
// In meters off each side of a stone's shape, which starts them apart.
constexpr float kGap = 0.01f;

constexpr Color kIron{52, 48, 50, 255};

Color Lighter(Color color) { return ColorBrightness(color, 0.18f); }

Color Darker(Color color) { return ColorBrightness(color, -0.15f); }

// From the foot of the tower to the top of its base.
constexpr float kFoot = kStep.y + kBase.y - kSunk;

Vector3 Around(float degrees, float out, float y) {
  return {out * std::sin(degrees * DEG2RAD), y,
          out * std::cos(degrees * DEG2RAD)};
}

// The stones of a course, four to a layer.
void Cut(Vector3 size, float foot, int layers, Color color, float cut,
         std::vector<TowerStone>& stones) {
  const float tall = size.y / static_cast<float>(layers);
  for (int layer = 0; layer < layers; ++layer) {
    const float joint = layer % 2 == 0 ? kJoint : 1.0f - kJoint;
    for (const float x : {-1.0f, 1.0f}) {
      for (const float z : {-1.0f, 1.0f}) {
        const float wide = size.x * (x < 0.0f ? joint : 1.0f - joint);
        const float deep = size.z * (z < 0.0f ? 1.0f - joint : joint);
        stones.push_back(
            {.cube = {
                 .position = {x * (size.x - wide) / 2.0f,
                              foot + tall * (0.5f + static_cast<float>(layer)),
                              z * (size.z - deep) / 2.0f},
                 .size = {wide, tall, deep},
                 .color = color,
                 .stone = cut}});
      }
    }
  }
}

Triangles MeshOf(Shape shape) {
  return shape == Shape::kSpire     ? Spire()
         : shape == Shape::kCrystal ? Crystal()
         : shape == Shape::kDisc    ? Disc()
                                    : Block();
}

// Relative to the middle of the cube, without its yaw.
std::vector<Vector3> CornersOf(const Cube& cube) {
  const Triangles mesh = MeshOf(cube.shape);
  const Vector3 size = cube.size - Vector3{2 * kGap, 2 * kGap, 2 * kGap};
  std::vector<Vector3> corners;
  for (int i = 0; i < mesh.size(); ++i) {
    for (const Vector3& corner : mesh.Corners(i)) {
      corners.push_back(corner * size);
    }
  }
  return corners;
}

}  // namespace

std::vector<TowerStone> TowerStones(Color faction, Color rock, float cut) {
  std::vector<TowerStone> stones;
  float up = kFoot + kStump;
  Cut({kCourses[0].x, kCourses[0].y - kStump, kCourses[0].z}, up, 1,
      Lighter(rock), cut, stones);
  up += kCourses[0].y - kStump + kLedge;
  for (std::size_t i = 1; i < kCourses.size(); ++i) {
    Cut(kCourses[i], up, 2, Lighter(rock), cut, stones);
    up += kCourses[i].y + kLedge;
  }
  Cut(kCap, up, 1, rock, cut, stones);
  const float hung = up - 0.2f;
  up += kCap.y;
  for (int side = 0; side < 4; ++side) {
    const float yaw = 90.0f * static_cast<float>(side);
    const float out = kCourses[1].x / 2 + 0.14f;
    stones.push_back({.cube = {.position = Around(yaw, out + kRod.z / 2, hung),
                               .size = kRod,
                               .color = kIron,
                               .yaw = yaw}});
    stones.push_back({.cube = {.position = Around(yaw, out + kBanner.z / 2,
                                                  hung - kBanner.y / 2),
                               .size = kBanner,
                               .color = faction,
                               .yaw = yaw},
                      .dyed = true});

    const float corner = yaw + 45.0f;
    stones.push_back(
        {.cube = {.position = Around(corner, 1.62f, kFoot + kCrystal.y / 3),
                  .size = kCrystal,
                  .color = Lighter(faction),
                  .shape = Shape::kCrystal,
                  .yaw = corner,
                  .glow = kCrystalGlow},
         .dyed = true,
         .health = kCrystals[side]});
    float claw = up;
    for (std::size_t i = 0; i < kClaw.size(); ++i) {
      const Stone& stone = kClaw[i];
      const bool tip = stone.shape == Shape::kSpire;
      stones.push_back({.cube = {.position = Around(corner, stone.out,
                                                    claw + stone.size.y / 2),
                                 .size = stone.size,
                                 .color = tip ? faction : rock,
                                 .shape = stone.shape,
                                 .stone = tip ? 0.0f : cut,
                                 .yaw = corner},
                        .dyed = tip,
                        .health = tip      ? kTips[side]
                                  : i == 1 ? kMiddles[side]
                                           : 0});
      claw += stone.size.y;
    }
  }
  return stones;
}

std::vector<Cube> TowerCubes(const Figure& figure, Color rock, float cut) {
  const Vector3& at = figure.position;
  std::vector<Cube> cubes;
  float up = at.y - kSunk;
  const auto stack = [&](Vector3 size, Color color, Shape shape = Shape::kBox) {
    cubes.push_back({.position = {at.x, up + size.y / 2, at.z},
                     .size = size,
                     .color = color,
                     .shape = shape,
                     .stone = cut});
    up += size.y;
  };
  stack(kStep, Darker(rock), Shape::kDisc);
  stack(kBase, rock);
  if (figure.to == protocol::MOTION_DEAD) {
    stack({kCourses[0].x, kStump, kCourses[0].z}, Lighter(rock));
    for (Cube broken : kBroken) {
      broken.position.x += at.x;
      broken.position.y = up + broken.size.y / 2;
      broken.position.z += at.z;
      broken.color = Lighter(rock);
      broken.stone = cut;
      cubes.push_back(broken);
    }
    return cubes;
  }
  for (const Vector3& course : kCourses) {
    stack(course, Lighter(rock));
    stack({course.x + 0.16f, kLedge, course.z + 0.16f}, rock);
  }
  stack(kCap, rock);
  const std::vector<TowerStone> stones = TowerStones(figure.color, rock, cut);
  for (int i = kCourseStones; i < std::ssize(stones); ++i) {
    if (std::ranges::any_of(figure.loose, [i](const Loose& loose) {
          return loose.bone == i && !loose.regrown;
        })) {
      continue;
    }
    Cube cube = stones[i].cube;
    cube.position = cube.position + at;
    cubes.push_back(cube);
  }
  return cubes;
}

Placing StoneIn(const Figure& figure, const TowerStone& stone) {
  return {.at = figure.position + stone.cube.position,
          .turn = QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f},
                                          stone.cube.yaw * DEG2RAD)};
}

skills::Fx TowerDust(Color rock) {
  skills::Fx dust;
  dust.set_kind(skills::Fx::PUFFS);
  dust.set_for_ms(300);
  dust.set_stay_ms(1500);
  dust.set_size(3.6f);
  dust.set_count(16);
  for (const float lighter : {0.45f, 0.25f}) {
    dust.add_shades(ColorToInt(ColorBrightness(rock, lighter)));
  }
  return dust;
}

std::vector<Limbs::Part> StonePartsOf(const std::vector<TowerStone>& stones) {
  std::vector<Limbs::Part> parts;
  for (int i = 0; i < std::ssize(stones); ++i) {
    const TowerStone& stone = stones[i];
    parts.push_back({.bone = i,
                     .health = stone.health,
                     .corners = CornersOf(stone.cube),
                     .color = stone.dyed ? WHITE : stone.cube.color,
                     .dyed = stone.dyed});
  }
  return parts;
}

std::vector<std::vector<Vector3>> StumpShapes() {
  std::vector<std::vector<Vector3>> shapes;
  float up = -kSunk;
  for (const Cube& cube :
       {Cube{.size = kStep, .shape = Shape::kDisc}, Cube{.size = kBase},
        Cube{.size = {kCourses[0].x, kStump, kCourses[0].z}}}) {
    std::vector<Vector3> corners = CornersOf(cube);
    for (Vector3& corner : corners) {
      corner.y += up + cube.size.y / 2;
    }
    up += cube.size.y;
    shapes.push_back(std::move(corners));
  }
  return shapes;
}

}  // namespace nanommo
