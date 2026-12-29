#ifndef NANOMMO_SERVER_WORLD_SLIDE_H_
#define NANOMMO_SERVER_WORLD_SLIDE_H_

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>

#include "common/terrain/coordinate.h"

namespace nanommo {

/// A turn, counterclockwise for a positive sine. The server and the clients
/// come to the same bits, which std::sin wouldn't give them.
struct SlideTurn {
  float cosine = 1.0f;
  float sine = 0.0f;

  /// The turn half way to another one.
  SlideTurn Halfway(SlideTurn other) const {
    const float x = cosine + other.cosine;
    const float z = sine + other.sine;
    const float length = std::sqrt(x * x + z * z);
    return {.cosine = x / length, .sine = z / length};
  }
};

/// A way along an obstacle, which is the blocked step along one axis alone, for
/// the walls on the grid, or turned.
struct SlideWay {
  float x = 0.0f;
  float z = 0.0f;
  /// Share of the blocked step that is left.
  float share = 0.0f;
  /// The turn, and the next smaller one.
  SlideTurn turn;
  SlideTurn before;
  bool turned = false;
};

/// The step turned, and shorter by the cosine of the turn.
inline SlideWay TurnedWay(float dx, float dz, SlideTurn turn,
                          SlideTurn before) {
  return {.x = turn.cosine * (turn.cosine * dx - turn.sine * dz),
          .z = turn.cosine * (turn.sine * dx + turn.cosine * dz),
          .share = turn.cosine,
          .turn = turn,
          .before = before,
          .turned = true};
}

/// The ways along an obstacle for a blocked step, longest first.
inline std::array<SlideWay, 12> SlideWays(float dx, float dz) {
  // 0, 15, 30, 45, 60 and 75 degrees.
  constexpr std::array<SlideTurn, 6> kTurns = {{{1.0f, 0.0f},
                                                {0.9659258f, 0.2588190f},
                                                {0.8660254f, 0.5f},
                                                {0.7071068f, 0.7071068f},
                                                {0.5f, 0.8660254f},
                                                {0.2588190f, 0.9659258f}}};
  const float length = std::max(std::sqrt(dx * dx + dz * dz), 1e-6f);
  std::array<SlideWay, 12> ways;
  ways[0] = {.x = dx, .share = std::abs(dx) / length};
  ways[1] = {.z = dz, .share = std::abs(dz) / length};
  std::size_t next = 2;
  for (std::size_t k = 1; k < kTurns.size(); ++k) {
    const SlideTurn& turn = kTurns.at(k);
    const SlideTurn& before = kTurns.at(k - 1);
    ways.at(next++) = TurnedWay(dx, dz, turn, before);
    ways.at(next++) = TurnedWay(dx, dz, {turn.cosine, -turn.sine},
                                {before.cosine, -before.sine});
  }
  std::ranges::stable_sort(ways, std::greater<>(), &SlideWay::share);
  return ways;
}

/// Moves toward a point up to the contact with the obstacle in the way, and
/// from there along it. `lands(from, x, z)` is the storey there, or nullopt if
/// it's blocked, and `put(x, z, storey)` moves `at`.
void Slide(Position& at, Coordinate to_x, Coordinate to_z, const auto& lands,
           const auto& put) {
  if (const std::optional<int> storey = lands(at, to_x, to_z)) {
    put(to_x, to_z, *storey);
    return;
  }
  // Bisects to the point of contact. Stopping short would let the client's
  // shorter prediction steps diverge. For a precision of 1.4 mm on a 0.35 m
  // step.
  constexpr int kHalvings = 8;
  const Position from = at;
  float open_part = 0.0f;
  float shut_part = 1.0f;
  for (int halving = 0; halving < kHalvings; ++halving) {
    const float middle = (open_part + shut_part) / 2.0f;
    const Coordinate x = from.x + (to_x - from.x) * middle;
    const Coordinate z = from.z + (to_z - from.z) * middle;
    if (const std::optional<int> storey = lands(from, x, z)) {
      open_part = middle;
      put(x, z, *storey);
    } else {
      shut_part = middle;
    }
  }
  const float dx = to_x - at.x;
  const float dz = to_z - at.z;
  const auto open = [&lands, &at](const SlideWay& way) {
    return lands(at, at.x + way.x, at.z + way.z);
  };
  for (SlideWay way : SlideWays(dx, dz)) {
    std::optional<int> storey = open(way);
    if (!storey) {
      continue;
    }
    // Down to a degree, or a small difference between the server and a client
    // would grow by the choice of another turn.
    constexpr int kTurnHalvings = 4;
    for (int halving = 0; way.turned && halving < kTurnHalvings; ++halving) {
      const SlideTurn middle = way.turn.Halfway(way.before);
      const SlideWay smaller = TurnedWay(dx, dz, middle, way.before);
      if (const std::optional<int> there = open(smaller)) {
        way = smaller;
        storey = there;
      } else {
        way.before = middle;
      }
    }
    put(at.x + way.x, at.z + way.z, *storey);
    return;
  }
}

}  // namespace nanommo

#endif  // NANOMMO_SERVER_WORLD_SLIDE_H_
