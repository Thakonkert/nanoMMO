#include "server/world/walking.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

#include "common/terrain/hexagon.h"
#include "server/world/slide.h"

namespace nanommo {

namespace {

constexpr float kBody = 0.4f;

// Meters.
constexpr float kShortStep = 0.25f;

void Step(const WorldGround& ground, Position& at, Coordinate to_x,
          Coordinate to_z, const Built* built, float deepest) {
  const auto lands = [&ground, built, deepest](
                         Position from, Coordinate x,
                         Coordinate z) -> std::optional<int> {
    if (built != nullptr && Blocks(*built, x.metres(), z.metres())) {
      return std::nullopt;
    }
    return ground.At(x.metres(), z.metres()).Step(from, x, z, deepest);
  };
  // The bed lifts a diver.
  const auto put = [&ground, &at](Coordinate x, Coordinate z, int storey) {
    at = {.x = x, .z = z, .storey = storey, .height = at.height};
    at = ground.At(at).Clamped(at);
  };
  Slide(at, to_x, to_z, lands, put);
}

// Share of the fastest swim along one axis, toward the middle of the ground,
// which `at` is from. `reach` is as far as a body gets from there.
float CurrentAt(const SwimRules& liquid, float at, float reach) {
  const float inside = reach - std::abs(at);
  if (inside >= liquid.current_from) {
    return 0.0f;
  }
  const float share =
      liquid.current * (1.0f - std::max(inside, 0.0f) / liquid.current_from);
  return at > 0.0f ? -share : share;
}

}  // namespace

float Column::Out(float x, float z) const {
  return hexagon ? Hexagon::Out(x - at.x, z - at.z)
                 : std::hypot(x - at.x, z - at.z);
}

bool Blocks(const Built& built, float x, float z) {
  for (const Wall& wall : built.walls) {
    const float dx = wall.to.x - wall.from.x;
    const float dz = wall.to.z - wall.from.z;
    const float length = dx * dx + dz * dz;
    const float along =
        length > 0.0f
            ? ((x - wall.from.x) * dx + (z - wall.from.z) * dz) / length
            : 0.0f;
    const float at = std::clamp(along, 0.0f, 1.0f);
    if (std::hypot(x - wall.from.x - at * dx, z - wall.from.z - at * dz) <
        wall.thickness / 2.0f + kBody) {
      return true;
    }
  }
  for (const Column& column : built.columns) {
    if (column.Out(x, z) < column.radius + kBody) {
      return true;
    }
  }
  return false;
}

Position Outside(const Column& column, Position at) {
  // Meters, clear of the rounding of positions in snapshots.
  constexpr float kClear = 0.05f;
  const float edge = column.radius + kBody + kClear;
  const float dx = at.x.metres() - column.at.x;
  const float dz = at.z.metres() - column.at.z;
  const float out = column.Out(at.x.metres(), at.z.metres());
  if (out >= edge) {
    return at;
  }
  const float share = out > 0.0f ? edge / out : 0.0f;
  at.x = column.at.x + dx * share;
  at.z = column.at.z + (out > 0.0f ? dz * share : edge);
  return at;
}

Place Round(const Built& built, Place from, Place to) {
  // Meters, for the rounding of positions.
  constexpr float kClear = 0.1f;
  const float way = std::hypot(to.x - from.x, to.z - from.z);
  if (way <= 0.0f) {
    return to;
  }
  const Place ahead{.x = (to.x - from.x) / way, .z = (to.z - from.z) / way};
  float nearest = way;
  Place next = to;
  for (const Column& column : built.columns) {
    // Around the corners of a hexagon.
    const float edge = (column.radius + kBody + kClear) *
                       (column.hexagon ? Hexagon::kCorner : 1.0f);
    const Place middle{.x = column.at.x - from.x, .z = column.at.z - from.z};
    const float along = middle.x * ahead.x + middle.z * ahead.z;
    const float aside = middle.x * ahead.z - middle.z * ahead.x;
    if (along <= 0.0f || along >= nearest || std::abs(aside) >= edge ||
        column.Out(to.x, to.z) < column.radius + kBody + kClear) {
      continue;
    }
    nearest = along;
    // The tangent on the side that the line passes.
    const float away = std::max(std::hypot(middle.x, middle.z), edge);
    const float turn = std::asin(edge / away) * (aside > 0.0f ? -1.0f : 1.0f);
    const float far = std::max(std::sqrt(away * away - edge * edge), 1.0f);
    const float yaw = std::atan2(middle.x, middle.z) + turn;
    next = {.x = from.x + far * std::sin(yaw),
            .z = from.z + far * std::cos(yaw)};
  }
  return next;
}

void Walk(const WorldGround& ground, Position& at, Coordinate to_x,
          Coordinate to_z, const Built* built, float deepest) {
  const Storeys* storeys = ground.At(at).storeys();
  if (storeys == nullptr ||
      !storeys->Near(at.x.metres(), at.z.metres(), to_x.metres(), to_z.metres(),
                     0.0f)) {
    Step(ground, at, to_x, to_z, built, deepest);
    return;
  }
  // Substeps, since a long one rises too far on stairs and tunnels through
  // rails.
  const float dx = to_x - at.x;
  const float dz = to_z - at.z;
  const int steps = std::max(
      static_cast<int>(std::ceil(std::sqrt(dx * dx + dz * dz) / kShortStep)),
      1);
  const Position start = at;
  Position last = start;
  for (int step = 1; step <= steps; ++step) {
    const float share = static_cast<float>(step) / static_cast<float>(steps);
    const Position next{.x = step == steps ? to_x : start.x + dx * share,
                        .z = step == steps ? to_z : start.z + dz * share};
    Step(ground, at, at.x + (next.x - last.x), at.z + (next.z - last.z), built,
         deepest);
    last = next;
  }
}

float SpeedAt(const WorldGround& ground, Position at, bool run,
              const Pace& pace) {
  const Terrain& tile = ground.At(at);
  const SwimRules& liquid = tile.shape().liquid;
  const float speed = run ? pace.run : pace.walk;
  const float depth = tile.Depth(at);
  if (depth <= 0.0f || liquid.floats <= 0.0f) {
    return speed;
  }
  return speed *
         (1.0f - (1.0f - liquid.pace) * std::min(depth / liquid.floats, 1.0f));
}

void WalkAlong(const WorldGround& ground, Position& at, float direction_x,
               float direction_z, bool run, float seconds, const Built* built,
               const Pace& pace, float rise) {
  // Here too, since the client's prediction passes raw key directions.
  const float length = std::hypot(direction_x, direction_z);
  if (length > 1.0f) {
    direction_x /= length;
    direction_z /= length;
  }
  const float speed = SpeedAt(ground, at, run, pace);
  float current_x = 0.0f;
  float current_z = 0.0f;
  if (const Terrain& tile = ground.At(at); tile.Swims(at)) {
    const SwimRules& liquid = tile.shape().liquid;
    const float fastest = pace.run * liquid.pace;
    const Place middle = ground.middle();
    current_x =
        fastest * CurrentAt(liquid, at.x.metres() - middle.x, ground.reach_x());
    current_z =
        fastest * CurrentAt(liquid, at.z.metres() - middle.z, ground.reach_z());
  }
  const Position to =
      ground.Inside(at.x + (direction_x * speed + current_x) * seconds,
                    at.z + (direction_z * speed + current_z) * seconds);
  Walk(ground, at, to.x, to.z, built);
  if (const Terrain& tile = ground.At(at); tile.Swims(at)) {
    const SwimRules& liquid = tile.shape().liquid;
    const float wish = std::clamp(rise, -1.0f, 1.0f);
    at.height += (liquid.buoyancy * (1.0f - std::abs(wish)) +
                  wish * (wish > 0.0f ? liquid.rise : liquid.dive)) *
                 seconds;
    at.height = std::min(at.height, Coordinate());
    at = tile.Clamped(at);
  }
}

void RoundOff(const WorldGround& ground, Position& at, const Built* built) {
  at.height = Coordinate::FromCentimetres(at.height.centimetres());
  const Terrain& tile = ground.At(at);
  if (tile.storeys() == nullptr ||
      !tile.storeys()->Near(at.x.metres(), at.z.metres(), at.x.metres(),
                            at.z.metres(), kRounded)) {
    return;
  }
  // Centimeters, enough to back out of a corner.
  constexpr int32_t kFar = 3;
  const Position from = at;
  std::optional<Position> nearest;
  float least = 0.0f;
  const auto consider = [&](int32_t across, int32_t down) {
    Position next{
        .x = Coordinate::FromCentimetres(from.x.centimetres() + across),
        .z = Coordinate::FromCentimetres(from.z.centimetres() + down),
        .height = from.height};
    const float dx = next.x - from.x;
    const float dz = next.z - from.z;
    const float apart = dx * dx + dz * dz;
    if ((nearest && apart >= least) ||
        (built != nullptr &&
         Blocks(*built, next.x.metres(), next.z.metres()))) {
      return;
    }
    if (const std::optional<int> storey =
            ground.At(next).Step(from, next.x, next.z, Terrain::kAnyDepth)) {
      next.storey = *storey;
      nearest = next;
      least = apart;
    }
  };
  consider(0, 0);
  if (!nearest) {
    // The rounded position is inside a wall, so search around it.
    for (int32_t down = -kFar; down <= kFar; ++down) {
      for (int32_t across = -kFar; across <= kFar; ++across) {
        consider(across, down);
      }
    }
  }
  at = nearest.value_or(from);
}

void Prowl(const WorldGround& ground, Position& at, Coordinate to_x,
           Coordinate to_z, float deepest) {
  const auto guarded = [&ground](Coordinate x, Coordinate z) {
    return ground.At(x.metres(), z.metres()).Guarded(x.metres(), z.metres());
  };
  if (guarded(to_x, to_z) && !guarded(at.x, at.z)) {
    return;
  }
  Walk(ground, at, to_x, to_z, nullptr, deepest);
}

}  // namespace nanommo
