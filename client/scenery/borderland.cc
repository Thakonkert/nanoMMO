#include "client/scenery/borderland.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include <raylib.h>

#include "common/content/continent.h"
#include "common/content/world.h"
#include "common/terrain/lands.h"
#include "common/terrain/noise.h"

namespace nanommo {

namespace {

// Added to the world seed.
constexpr uint32_t kSpots = 6301;
constexpr uint32_t kFlecks = 6302;

// Meters across the noise of the ragged edge, and how far it moves the share in
// the middle of the band.
constexpr float kSpot = 26.0f;
constexpr float kFleck = 7.0f;
constexpr float kSpotted = 0.34f;
constexpr float kFlecked = 0.12f;

// South() between which the plants of the southern land begin to grow.
constexpr float kPlantsFrom = 0.42f;
constexpr float kPlantsFull = 0.88f;

float Smooth(float t) {
  const float clamped = std::clamp(t, 0.0f, 1.0f);
  return clamped * clamped * (3.0f - 2.0f * clamped);
}

uint32_t Between(uint32_t north, uint32_t south, float share) {
  return static_cast<uint32_t>(
      ColorToInt(ColorLerp(GetColor(north), GetColor(south), share)));
}

Borderland::Ground GroundOf(int land, const NoiseOrigin& origin) {
  const world::Biome& biome = BiomeOf(land);
  return {.origin = origin,
          .look = LookOf(land),
          .floor = biome.floor(),
          .turf = biome.turf(),
          .biome = &biome};
}

Borderland::Ground GroundBetween(const Borderland::Ground& north,
                                 const Borderland::Ground& south,
                                 const world::Continent::Stretch& stretch) {
  const float at = stretch.at();
  Borderland::Ground ground = north;
  ground.at = at;
  ground.biome = nullptr;

  Look& look = ground.look;
  look.sand = ColorLerp(north.look.sand, south.look.sand, at);
  look.grass = GetColor(stretch.soil());
  look.rock = ColorLerp(north.look.rock, south.look.rock, at);
  look.snow = ColorLerp(north.look.snow, south.look.snow, at);
  // Dead trees alone take the dark tint of a burnt land.
  look.trees = ColorLerp(north.look.trees, south.look.trees, at * at);
  look.belts = {
      .rock = std::lerp(north.look.belts.rock, south.look.belts.rock, at),
      .snow = std::lerp(north.look.belts.snow, south.look.belts.snow, at)};

  world::Floor& floor = ground.floor;
  floor.set_soil(stretch.soil());
  floor.set_patches(stretch.patches());
  floor.set_woods(Between(north.floor.woods(), south.floor.woods(), at));
  floor.set_mud(Between(north.floor.mud(), stretch.soil(), at));
  floor.set_mud_share(
      std::lerp(north.floor.mud_share(), south.floor.mud_share(), at));

  world::Turf& turf = ground.turf;
  if (!stretch.turf().tips().empty()) {
    turf.clear_tips();
  }
  if (!stretch.turf().heads().colors().empty()) {
    turf.mutable_heads()->clear_colors();
  }
  turf.MergeFrom(stretch.turf());
  return ground;
}

}  // namespace

NoiseOrigin OriginOf(const Terrain& terrain) {
  return {.seed = terrain.seed(), .middle = terrain.middle()};
}

Borderland::Borderland(const Terrain& terrain, int land,
                       const world::World& world) {
  const TileJoin& join = terrain.shape().join;
  if (join.empty()) {
    return;
  }
  world_seed_ = terrain.seed() - join.land_seed;
  const std::vector<Tile> tiles = TilesOf(world);
  const auto origin = [&](const Tile& tile) {
    return NoiseOrigin{.seed = world_seed_ + world.lands(tile.land).seed(),
                       .middle = tile.middle};
  };
  for (std::size_t k = 0; k + 1 < tiles.size(); ++k) {
    const Tile& north = tiles[k];
    const Tile& south = tiles[k + 1];
    if (north.land != land && south.land != land) {
      continue;
    }
    const world::Continent::Neck& neck =
        world.continent().necks(static_cast<int>(k));
    std::vector<Ground> grounds;
    grounds.push_back(GroundOf(north.land, origin(north)));
    Ground last = GroundOf(south.land, origin(south));
    last.at = 1.0f;
    for (const world::Continent::Stretch& stretch : neck.stretches()) {
      grounds.push_back(GroundBetween(grounds.front(), last, stretch));
    }
    grounds.push_back(std::move(last));
    const bool to_south = north.land == land;
    const Tile& other = to_south ? south : north;
    neighbors_.push_back(
        {.land = other.land,
         .origin = origin(other),
         .biome = &BiomeOf(other.land),
         .seam = south.middle.z - 0.5f * kTileSize,
         .south = to_south,
         .road = to_south ? neck.south().earth() : neck.north().earth(),
         .stones = LandOf(world, other.land).stones(),
         .grounds = std::move(grounds)});
  }
  for (GroveWild& each : GroveWildsOf(world, land)) {
    grown_.push_back(
        {.wild = std::move(each.wild),
         .tint = neighbors_[each.seam].grounds[each.grove].look.trees});
  }
}

float Borderland::Share(const Neighbor& neighbor, float /*x*/, float z) const {
  const float south = SouthShare(neighbor.seam, z);
  return neighbor.south ? south : 1.0f - south;
}

float Borderland::South(const Neighbor& neighbor, float x, float z) const {
  const float share = SouthShare(neighbor.seam, z);
  if (share <= 0.0f || share >= 1.0f) {
    return share;
  }
  const float noise =
      kSpotted * Fractal(world_seed_ + kSpots, x / kSpot, z / kSpot, 2) +
      kFlecked * Fractal(world_seed_ + kFlecks, x / kFleck, z / kFleck, 2);
  // Without noise at the ends of the band.
  return std::clamp(share + noise * 4.0f * share * (1.0f - share), 0.0f, 1.0f);
}

Borderland::Mix Borderland::MixAt(const Neighbor& neighbor, float south) {
  const std::vector<Ground>& grounds = neighbor.grounds;
  std::size_t north = 0;
  while (north + 2 < grounds.size() && south >= grounds[north + 1].at) {
    ++north;
  }
  const float from = grounds[north].at;
  const float to = grounds[north + 1].at;
  return {.north = north,
          .next = std::clamp((south - from) / (to - from), 0.0f, 1.0f)};
}

Look Borderland::LookAt(const Look& own, float x, float z) const {
  for (const Neighbor& neighbor : neighbors_) {
    if (Share(neighbor, x, z) <= 0.0f) {
      continue;
    }
    const auto [north, next] = MixAt(neighbor, South(neighbor, x, z));
    const Look& from = neighbor.grounds[north].look;
    const Look& to = neighbor.grounds[north + 1].look;
    Look look = own;
    look.sand = ColorLerp(from.sand, to.sand, next);
    look.grass = ColorLerp(from.grass, to.grass, next);
    look.rock = ColorLerp(from.rock, to.rock, next);
    look.snow = ColorLerp(from.snow, to.snow, next);
    look.trees = ColorLerp(from.trees, to.trees, next);
    return look;
  }
  return own;
}

float Borderland::Plants(const Neighbor& neighbor, float x, float z) const {
  const float south = South(neighbor, x, z);
  const float share = neighbor.south ? south : 1.0f - south;
  return Smooth((share - kPlantsFrom) / (kPlantsFull - kPlantsFrom));
}

float Borderland::OwnPlants(float x, float z) const {
  float own = 1.0f;
  for (const Neighbor& neighbor : neighbors_) {
    const float south = South(neighbor, x, z);
    const float share = neighbor.south ? 1.0f - south : south;
    own = std::min(own,
                   Smooth((share - kPlantsFrom) / (kPlantsFull - kPlantsFrom)));
  }
  return own;
}

float ShareAt(const Terrain& terrain, float z) {
  float share = 1.0f;
  for (const Seam& seam : terrain.shape().join.seams) {
    const float south = SouthShare(seam.z, z);
    share *= terrain.middle().z > seam.z ? south : 1.0f - south;
  }
  return share;
}

float FromSeams(const Terrain& terrain, float z, float reach) {
  float share = 1.0f;
  for (const Seam& seam : terrain.shape().join.seams) {
    share = std::min(share, Smooth(std::abs(z - seam.z) / reach));
  }
  return share;
}

}  // namespace nanommo
