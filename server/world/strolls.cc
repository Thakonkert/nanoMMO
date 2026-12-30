#include "server/world/strolls.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numbers>
#include <optional>
#include <random>
#include <tuple>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/str_cat.h"

#include "common/terrain/lands.h"
#include "server/world/npcs.h"

namespace nanommo {

namespace {

// Meters between a stop and the end of the path to it, at most.
constexpr float kMissed = 0.3f;

// Meters that a stop moves to get off a tree or a stone, at most.
constexpr float kBeside = 2.0f;

// Radians that a player goes round an NPC before it turns after them.
constexpr float kFollows = 0.2f;

// Share of a rest by which it can last longer.
constexpr float kLonger = 0.5f;

// Meters past kTalkReach within which an NPC keeps facing a player.
constexpr float kLetsGo = 2.0f;

float Apart(float a, float b) {
  return std::abs(std::remainder(a - b, 2.0f * std::numbers::pi_v<float>));
}

void SetOff(Npc& npc) {
  const Position& to = npc.round[npc.next].at;
  npc.walks = true;
  if (to.x != npc.x || to.z != npc.z) {
    npc.heading = std::atan2(to.x - npc.x, to.z - npc.z);
  }
  npc.yaw = npc.heading;
}

void Rest(Npc& npc, const Corner& corner, std::mt19937& random) {
  std::uniform_real_distribution<float> longer(1.0f, 1.0f + kLonger);
  npc.walks = false;
  npc.rest = std::chrono::duration_cast<std::chrono::nanoseconds>(
      corner.rest * longer(random));
  npc.heading = corner.yaw.value_or(npc.heading);
  npc.yaw = npc.heading;
}

void Walk(Npc& npc, float step, std::mt19937& random) {
  const Corner& corner = npc.round[npc.next];
  const float dx = corner.at.x - npc.x;
  const float dz = corner.at.z - npc.z;
  const float distance = std::hypot(dx, dz);
  if (distance > step) {
    MoveTo(npc, {.x = npc.x + dx / distance * step,
                 .z = npc.z + dz / distance * step,
                 .storey = npc.storey});
    return;
  }
  MoveTo(npc, corner.at);
  npc.next = (npc.next + 1) % npc.round.size();
  if (corner.rest > std::chrono::nanoseconds::zero()) {
    Rest(npc, corner, random);
  } else {
    SetOff(npc);
  }
}

void Go(Npc& npc, const Player* with, std::chrono::nanoseconds time,
        std::mt19937& random) {
  if (npc.with != 0) {
    npc.stays -= time;
    const bool near =
        with != nullptr && with->storey == npc.storey &&
        std::hypot(with->x - npc.x, with->z - npc.z) < kTalkReach + kLetsGo;
    if (near && npc.stays > std::chrono::nanoseconds::zero()) {
      const float yaw = std::atan2(with->x - npc.x, with->z - npc.z);
      if (npc.heeds != npc.with || Apart(yaw, npc.yaw) > kFollows) {
        npc.yaw = yaw;
      }
      npc.heeds = npc.with;
      npc.walks = false;
      return;
    }
    npc.with = 0;
    npc.heeds = 0;
    npc.yaw = npc.heading;
  }
  if (npc.round.empty()) {
    return;
  }
  if (npc.rest > std::chrono::nanoseconds::zero()) {
    npc.rest -= time;
    return;
  }
  if (!npc.walks) {
    SetOff(npc);
  }
  Walk(npc, npc.pace * std::chrono::duration<float>(time).count(), random);
}

/// The corners of a path that ends at a place, or none.
std::vector<Position> WayBetween(const Position& from, const Position& to,
                                 const WorldGround& ground, Paths& paths) {
  std::vector<Position> way = paths.Route(ground, from, to);
  if (!way.empty() &&
      (way.back().storey != to.storey ||
       std::hypot(way.back().x - to.x, way.back().z - to.z) > kMissed)) {
    way.clear();
  }
  return way;
}

/// The corners between two places, or nullopt if no path goes there.
std::optional<std::vector<Position>> CornersBetween(const Position& from,
                                                    const Position& to,
                                                    const WorldGround& ground,
                                                    Paths& paths) {
  // Near a wall, the samples of a line can miss it one way alone.
  if (paths.Straight(ground, from, to) || paths.Straight(ground, to, from)) {
    return std::vector<Position>();
  }
  std::vector<Position> way = WayBetween(from, to, ground, paths);
  if (way.empty()) {
    // A search leaves a place beside a wall that it can't go up to.
    way = WayBetween(to, from, ground, paths);
    if (way.empty()) {
      return std::nullopt;
    }
    std::reverse(way.begin(), way.end() - 1);
  }
  way.pop_back();
  return way;
}

/// Open places around a stop, the nearest first.
std::vector<Position> PlacesBeside(const Position& stop, const Terrain& terrain,
                                   const WorldGround& ground,
                                   const Paths& paths) {
  constexpr int kTurns = 8;
  constexpr int kRings = 4;
  std::vector<Position> places;
  for (int ring = 1; ring <= kRings; ++ring) {
    const float out = kBeside * static_cast<float>(ring) / kRings;
    for (int turn = 0; turn < kTurns; ++turn) {
      const float angle =
          2.0f * std::numbers::pi_v<float> * static_cast<float>(turn) / kTurns;
      const Position place{.x = stop.x + out * std::cos(angle),
                           .z = stop.z + out * std::sin(angle),
                           .storey = stop.storey};
      if (terrain.Walkable(place) && paths.Stands(ground, place)) {
        places.push_back(place);
      }
    }
  }
  return places;
}

}  // namespace

absl::StatusOr<std::vector<Corner>> RoundOf(const npcs::Spawn& spawn,
                                            const WorldGround& ground,
                                            Paths& paths) {
  const Terrain& terrain = ground.Of(LandNamed(spawn.land()));
  const auto place_at = [&](float x, float z, float yaw) {
    npcs::Spawn moved = spawn;
    moved.set_x(spawn.x() + x);
    moved.set_z(spawn.z() + z);
    moved.set_yaw(yaw);
    return PlaceOf(terrain, moved);
  };
  std::vector<Corner> round;
  const NpcPlace home = place_at(0.0f, 0.0f, spawn.yaw());
  Position from{.x = home.x, .z = home.z, .storey = home.storey};
  const auto go = [&](const NpcPlace& place, std::optional<float> yaw,
                      uint32_t rest_ms) {
    Position to{.x = place.x, .z = place.z, .storey = place.storey};
    const bool walkable = terrain.Walkable(to);
    std::optional<std::vector<Position>> way;
    if (walkable) {
      way = CornersBetween(from, to, ground, paths);
    }
    if (!way) {
      // Another terrain seed can put a tree on a stop or around it.
      for (const Position& beside : PlacesBeside(to, terrain, ground, paths)) {
        way = CornersBetween(from, beside, ground, paths);
        if (way) {
          to = beside;
          break;
        }
      }
    }
    if (!way) {
      return absl::InvalidArgumentError(absl::StrCat(
          walkable ? "no path goes to " : "the ground isn't walkable at ",
          place.x, ", ", place.z));
    }
    for (const Position& corner : *way) {
      round.push_back({.at = corner});
    }
    round.push_back(
        {.at = to, .rest = std::chrono::milliseconds(rest_ms), .yaw = yaw});
    from = to;
    return absl::OkStatus();
  };
  for (const npcs::Stop& stop : spawn.route().stops()) {
    const NpcPlace place = place_at(stop.x(), stop.z(), stop.yaw());
    const absl::Status went =
        go(place, stop.has_yaw() ? std::optional(place.yaw) : std::nullopt,
           stop.rest_ms());
    if (!went.ok()) {
      return went;
    }
  }
  if (!round.empty()) {
    const absl::Status went = go(home, home.yaw, spawn.route().rest_ms());
    if (!went.ok()) {
      return went;
    }
  }
  return round;
}

void Stroll(Npc& npc, const Player* with, std::chrono::nanoseconds time,
            std::mt19937& random) {
  const auto told = [&npc] {
    return std::tuple(npc.walks, npc.next, npc.yaw, npc.heeds);
  };
  const auto before = told();
  Go(npc, with, time, random);
  npc.news = told() != before;
}

}  // namespace nanommo
