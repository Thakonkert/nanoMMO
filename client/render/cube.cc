#include "client/render/cube.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>
#include <utility>

#include <raylib.h>
#include <raymath.h>

#include "common/terrain/noise.h"

namespace nanommo {

namespace {

constexpr int kSides = 24;

// Height and half width of the shoulder below the tip.
constexpr float kShoulder = 0.2f;
constexpr float kNarrow = 0.38f;

// Orients the triangle away from the center, which works for convex shapes.
void AddOutward(Triangles& triangles, Vector3 a, Vector3 b, Vector3 c,
                Vector3 middle, Color color = WHITE) {
  const Vector3 centre =
      Vector3Scale(Vector3Add(Vector3Add(a, b), c), 1.0f / 3);
  if (Vector3DotProduct(FaceNormal(a, b, c), Vector3Subtract(centre, middle)) <
      0.0f) {
    std::swap(b, c);
  }
  triangles.Add(a, b, c, color);
}

void AddOutward(Triangles& triangles, Vector3 a, Vector3 b, Vector3 c,
                Vector3 d, Vector3 middle, Color color = WHITE) {
  AddOutward(triangles, a, b, c, middle, color);
  AddOutward(triangles, a, c, d, middle, color);
}

// Of a claw, across it at a height.
struct Ring {
  float y = 0.0f;
  float z = 0.0f;
  float half = 0.0f;
};

// A six-sided body through rings, with an edge ahead. A ring without a width is
// a point.
Triangles Loft(std::span<const Ring> rings) {
  constexpr int kEdges = 6;
  Triangles loft;
  const auto corner = [](const Ring& ring, int k) {
    const float turn = 2.0f * PI * static_cast<float>(k % kEdges) / kEdges;
    return Vector3{ring.half * std::sin(turn), ring.y,
                   ring.z + ring.half * std::cos(turn)};
  };
  for (std::size_t i = 0; i + 1 < rings.size(); ++i) {
    const Ring& low = rings[i];
    const Ring& high = rings[i + 1];
    const Vector3 middle{0.0f, (low.y + high.y) / 2.0f,
                         (low.z + high.z) / 2.0f};
    for (int k = 0; k < kEdges; ++k) {
      AddOutward(loft, corner(low, k), corner(low, k + 1), corner(high, k + 1),
                 middle);
      if (high.half > 0.0f) {
        AddOutward(loft, corner(low, k), corner(high, k + 1), corner(high, k),
                   middle);
      }
    }
  }
  for (const Ring& end : {rings.front(), rings.back()}) {
    if (end.half <= 0.0f) {
      continue;
    }
    for (int k = 1; k + 1 < kEdges; ++k) {
      AddOutward(loft, corner(end, 0), corner(end, k), corner(end, k + 1),
                 {0.0f, 0.0f, 0.0f});
    }
  }
  return loft;
}

}  // namespace

Triangles Block() {
  Triangles block;
  const Vector3 middle{0.0f, 0.0f, 0.0f};
  for (int axis = 0; axis < 3; ++axis) {
    for (const float side : {-0.5f, 0.5f}) {
      const auto corner = [axis, side](float u, float v) {
        std::array<float, 3> at{};
        at[axis] = side;
        at[(axis + 1) % 3] = u;
        at[(axis + 2) % 3] = v;
        return Vector3{at[0], at[1], at[2]};
      };
      AddOutward(block, corner(-0.5f, -0.5f), corner(0.5f, -0.5f),
                 corner(0.5f, 0.5f), middle);
      AddOutward(block, corner(-0.5f, -0.5f), corner(0.5f, 0.5f),
                 corner(-0.5f, 0.5f), middle);
    }
  }
  return block;
}

Triangles Disc() {
  Triangles disc;
  const Vector3 middle{0.0f, 0.0f, 0.0f};
  const auto rim = [](int side, float y) {
    const float angle = 2.0f * std::numbers::pi_v<float> * side / kSides;
    return Vector3{0.5f * std::cos(angle), y, 0.5f * std::sin(angle)};
  };
  for (int side = 0; side < kSides; ++side) {
    const Vector3 top = rim(side, 0.5f);
    const Vector3 next_top = rim(side + 1, 0.5f);
    const Vector3 bottom = rim(side, -0.5f);
    const Vector3 next_bottom = rim(side + 1, -0.5f);
    AddOutward(disc, {0.0f, 0.5f, 0.0f}, top, next_top, middle);
    AddOutward(disc, bottom, next_bottom, next_top, middle);
    AddOutward(disc, bottom, next_top, top, middle);
  }
  return disc;
}

Triangles Spire() {
  Triangles spire;
  const Vector3 middle{0.0f, 0.0f, 0.0f};
  constexpr std::array<Vector2, 4> kCorners = {
      {{-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}}};
  const Vector3 point{0.0f, 0.5f, 0.0f};
  for (std::size_t i = 0; i < kCorners.size(); ++i) {
    const Vector2 here = kCorners[i];
    const Vector2 next = kCorners[(i + 1) % kCorners.size()];
    const Vector3 low{0.5f * here.x, -0.5f, 0.5f * here.y};
    const Vector3 next_low{0.5f * next.x, -0.5f, 0.5f * next.y};
    const Vector3 high{kNarrow * here.x, kShoulder, kNarrow * here.y};
    const Vector3 next_high{kNarrow * next.x, kShoulder, kNarrow * next.y};
    AddOutward(spire, low, next_low, next_high, middle);
    AddOutward(spire, low, next_high, high, middle);
    AddOutward(spire, high, next_high, point, middle);
  }
  return spire;
}

Triangles Crystal() {
  Triangles crystal;
  const Vector3 middle{0.0f, 0.0f, 0.0f};
  constexpr int kSides = 6;
  constexpr float kBand = 0.18f;
  const Vector3 top{0.0f, 0.5f, 0.0f};
  const Vector3 bottom{0.0f, -0.5f, 0.0f};
  for (int i = 0; i < kSides; ++i) {
    const float turn = 2.0f * PI * static_cast<float>(i) / kSides;
    const float next_turn = 2.0f * PI * static_cast<float>(i + 1) / kSides;
    const Vector3 low{0.5f * std::cos(turn), -kBand, 0.5f * std::sin(turn)};
    const Vector3 high{low.x, kBand, low.z};
    const Vector3 next_low{0.5f * std::cos(next_turn), -kBand,
                           0.5f * std::sin(next_turn)};
    const Vector3 next_high{next_low.x, kBand, next_low.z};
    AddOutward(crystal, low, next_low, next_high, middle);
    AddOutward(crystal, low, next_high, high, middle);
    AddOutward(crystal, high, next_high, top, middle);
    AddOutward(crystal, next_low, low, bottom, middle);
  }
  return crystal;
}

Triangles RingStone() {
  constexpr float kInner = 0.3f;
  constexpr float kBevel = 0.028f;
  constexpr float kBevelUp = 0.07f;
  constexpr float kHalfTurn = PI / kRingStones;
  constexpr float kFront = kHalfTurn - 2.0f * kBevel;
  const Vector3 middle{0.0f, 0.0f, 0.0f};
  const auto at = [](float turn, float out, float y) {
    return Vector3{out * std::sin(turn), y, out * std::cos(turn) - kRingMiddle};
  };
  // The edges of the front are back by the bevel.
  constexpr std::array<float, 5> kTurns = {-kHalfTurn, -kFront, 0.0f, kFront,
                                           kHalfTurn};
  constexpr std::array<float, 4> kRows = {-0.5f, -0.5f + kBevelUp,
                                          0.5f - kBevelUp, 0.5f};
  const auto front = [&](std::size_t column, std::size_t row) {
    const bool edge = column == 0 || column + 1 == kTurns.size() || row == 0 ||
                      row + 1 == kRows.size();
    return at(kTurns[column], edge ? 0.5f - kBevel : 0.5f, kRows[row]);
  };
  Triangles stone;
  for (std::size_t row = 0; row + 1 < kRows.size(); ++row) {
    for (std::size_t column = 0; column + 1 < kTurns.size(); ++column) {
      AddOutward(stone, front(column, row), front(column + 1, row),
                 front(column + 1, row + 1), front(column, row + 1), middle);
    }
  }
  const auto back = [&](float side, float y) {
    return at(side * kHalfTurn, kInner, y);
  };
  for (const std::size_t row : {std::size_t{0}, kRows.size() - 1}) {
    const float y = kRows[row];
    AddOutward(stone, back(-1.0f, y), back(1.0f, y),
               front(kTurns.size() - 1, row), middle);
    for (std::size_t column = 0; column + 1 < kTurns.size(); ++column) {
      AddOutward(stone, back(-1.0f, y), front(column, row),
                 front(column + 1, row), middle);
    }
  }
  for (const float side : {-1.0f, 1.0f}) {
    const std::size_t column = side < 0.0f ? 0 : kTurns.size() - 1;
    AddOutward(stone, back(side, -0.5f), front(column, 0),
               front(column, kRows.size() - 1), back(side, 0.5f), middle);
  }
  AddOutward(stone, back(-1.0f, -0.5f), back(1.0f, -0.5f), back(1.0f, 0.5f),
             back(-1.0f, 0.5f), middle);
  return stone;
}

Triangles Horn() {
  constexpr int kRings = 4;
  std::array<Ring, kRings> rings;
  for (int k = 0; k < kRings; ++k) {
    const float up = static_cast<float>(k) / (kRings - 1);
    rings[k] = {.y = up - 0.5f,
                .z = kHornOut * std::sin(0.5f * PI * up),
                .half = 0.5f * std::lerp(1.0f, kHornHead, up)};
  }
  return Loft(rings);
}

Triangles HornTip() {
  constexpr int kRings = 5;
  std::array<Ring, kRings> rings;
  for (int k = 0; k < kRings; ++k) {
    const float up = static_cast<float>(k) / (kRings - 1);
    rings[k] = {.y = up - 0.5f,
                .z = -kTipIn * up * up,
                .half = 0.5f * std::sqrt(1.0f - up)};
  }
  return Loft(rings);
}

Triangles Swallowtail() {
  constexpr float kNotch = -0.34f;
  // Of the share of the outline that the cloth inside the hem has.
  constexpr float kInside = 0.8f;
  constexpr Color kHem{150, 150, 150, 255};
  const Vector3 middle{0.0f, 0.0f, 0.0f};
  const std::array<Vector2, 5> outline = {{{-0.5f, 0.5f},
                                           {-0.5f, -0.5f},
                                           {0.0f, kNotch},
                                           {0.5f, -0.5f},
                                           {0.5f, 0.5f}}};
  const auto at = [](Vector2 point, float z) {
    return Vector3{point.x, point.y, z};
  };
  const auto within = [&](std::size_t k) {
    return Vector2Scale(outline[k % outline.size()], kInside);
  };
  Triangles banner;
  for (const float side : {-0.5f, 0.5f}) {
    AddOutward(banner, at(within(0), side), at(within(1), side),
               at(within(2), side), middle);
    AddOutward(banner, at(within(0), side), at(within(2), side),
               at(within(4), side), middle);
    AddOutward(banner, at(within(2), side), at(within(3), side),
               at(within(4), side), middle);
  }
  for (std::size_t k = 0; k < outline.size(); ++k) {
    const Vector2 a = outline[k];
    const Vector2 b = outline[(k + 1) % outline.size()];
    AddOutward(banner, at(a, -0.5f), at(b, -0.5f), at(b, 0.5f), at(a, 0.5f),
               middle, kHem);
    for (const float side : {-0.5f, 0.5f}) {
      AddOutward(banner, at(a, side), at(b, side), at(within(k + 1), side),
                 at(within(k), side), middle, kHem);
    }
  }
  return banner;
}

Triangles MeshOf(Shape shape) {
  switch (shape) {
    case Shape::kDisc:
      return Disc();
    case Shape::kSpire:
      return Spire();
    case Shape::kCrystal:
      return Crystal();
    case Shape::kRingStone:
      return RingStone();
    case Shape::kHorn:
      return Horn();
    case Shape::kTip:
      return HornTip();
    case Shape::kBanner:
      return Swallowtail();
    case Shape::kBox:
    case Shape::kRock:
      break;
  }
  return Block();
}

Matrix PlaceOf(const Cube& cube, float seconds) {
  const Vector3& at = cube.position;
  const Matrix size = MatrixScale(cube.size.x, cube.size.y, cube.size.z);
  if (!cube.drifts) {
    return size * MatrixRotateY(cube.yaw * DEG2RAD) *
           MatrixTranslate(at.x, at.y, at.z);
  }
  const uint32_t seed =
      Hash(static_cast<uint32_t>(std::lround(cube.position.x * 10.0f)),
           static_cast<int32_t>(std::lround(cube.position.z * 10.0f)), 7);
  const auto roll = [seed](int die, int round) {
    return static_cast<float>(Hash(seed, die, round) & 0xffff) / 65535.0f;
  };
  const float t = seconds;
  const float way = roll(1, 0) < 0.5f ? -1.0f : 1.0f;
  const float spin = way * (40.0f + 30.0f * roll(2, 0)) * t + cube.yaw;
  float rise = 0.3f + 0.1f * std::sin(1.1f * t + 6.2832f * roll(0, 0));
  const float whiles = t * (0.1f + 0.06f * roll(3, 0)) + roll(4, 0);
  const int now = static_cast<int>(std::floor(whiles));
  float flip = 0.0f;
  Vector3 level{1.0f, 0.0f, 0.0f};
  if (roll(5, now) < 0.5f) {
    const float s = std::clamp((whiles - static_cast<float>(now) - 0.7f) / 0.3f,
                               0.0f, 1.0f);
    const float eased = s * s * (3.0f - 2.0f * s);
    flip = (roll(6, now) < 0.5f ? -360.0f : 360.0f) * eased;
    const float across = 6.2832f * roll(7, now);
    level = {std::cos(across), 0.0f, std::sin(across)};
    rise += 0.2f * std::sin(PI * eased);
  }
  const Quaternion turn = QuaternionMultiply(
      QuaternionFromAxisAngle(level, flip * DEG2RAD),
      QuaternionFromAxisAngle({0.0f, 1.0f, 0.0f}, spin * DEG2RAD));
  return size * QuaternionToMatrix(turn) *
         MatrixTranslate(at.x, at.y + rise, at.z);
}

}  // namespace nanommo
