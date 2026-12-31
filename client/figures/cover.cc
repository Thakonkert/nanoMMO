#include "client/figures/cover.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <span>

#include <raymath.h>

namespace nanommo {

std::optional<HiddenDepths> CoverOf(const Viewpoint& sight, Vector3 caster,
                                    std::span<const Stature> struck) {
  if (struck.empty()) {
    return std::nullopt;
  }
  // Limbs and weapons reach out of the body's box.
  constexpr float kLimbs = 0.25f;
  // Strokes this far behind a body still belong to the blow.
  constexpr float kBehind = 1.5f;
  // Half of a player, with room for the arms.
  constexpr float kCaster = 0.4f;
  constexpr float kNearest = 0.6f;
  const auto depth = [&sight](Vector3 at) {
    return Vector3DotProduct(Vector3Subtract(at, sight.eye), sight.forward);
  };
  HiddenDepths cover{.front = std::numeric_limits<float>::infinity(),
                     .back = -std::numeric_limits<float>::infinity()};
  for (const Stature& body : struck) {
    const float middle = depth(body.at);
    const float half = std::max(body.half_wide, body.half_long) + kLimbs;
    cover.front = std::min(cover.front, middle - half);
    cover.back = std::max(cover.back, middle + half);
  }
  cover.back += kBehind;
  if (const float own = depth(caster); own < cover.front) {
    cover.front = std::max(cover.front, own + kCaster);
  }
  cover.front = std::max(cover.front, kNearest);
  if (cover.front >= cover.back) {
    return std::nullopt;
  }
  return cover;
}

float Uncovered(float depth, const HiddenDepths& cover) {
  return depth <= cover.front
             ? depth
             : cover.front + std::max(depth - cover.back, 0.0f);
}

bool StandsBefore(skills::Fx::Kind kind) {
  switch (kind) {
    case skills::Fx::ARCS:
    case skills::Fx::BRUSH:
    case skills::Fx::BURST:
    case skills::Fx::CUT:
    case skills::Fx::DART:
    case skills::Fx::FIREBIRD:
    case skills::Fx::HOLE:
    case skills::Fx::LANCE:
    case skills::Fx::LETTER:
    case skills::Fx::LIGHT:
    case skills::Fx::LIGHTNING:
    case skills::Fx::PACKET:
    case skills::Fx::POLYGON:
    case skills::Fx::RIFT:
    case skills::Fx::SCATTER:
    case skills::Fx::STARBURST:
    case skills::Fx::SWELL:
    case skills::Fx::THUNDER:
      return true;
    default:
      return false;
  }
}

}  // namespace nanommo
