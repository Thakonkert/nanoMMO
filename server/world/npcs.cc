#include "server/world/npcs.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numbers>
#include <utility>
#include <vector>

#include "absl/log/log.h"

#include "common/content/continent.h"
#include "common/terrain/ground.h"
#include "common/terrain/lands.h"
#include "server/world/strolls.h"

namespace nanommo {

NpcPlace PlaceOf(const Terrain& terrain, const npcs::Spawn& spawn) {
  if (spawn.way() == npcs::Spawn::NONE) {
    const Place at = terrain.InWorld({.x = spawn.x(), .z = spawn.z()});
    return {.x = at.x, .z = at.z, .yaw = spawn.yaw(), .storey = spawn.storey()};
  }
  // Same orientation as the buildings at a gate, facing out.
  const int way = static_cast<int>(spawn.way()) - 1;
  const float turn = std::numbers::pi_v<float> / 2.0f * static_cast<float>(way);
  const Place wall = terrain.WayIn(way);
  return {.x = wall.x + spawn.x() * std::cos(turn) + spawn.z() * std::sin(turn),
          .z = wall.z + spawn.x() * std::sin(turn) - spawn.z() * std::cos(turn),
          .yaw = std::numbers::pi_v<float> - turn + spawn.yaw()};
}

void LightFires(World& world, int land, const world::World& lands) {
  if (land >= lands.lands_size()) {
    return;
  }
  const Terrain& terrain = world.ground().Of(land);
  for (const world::Place& fire : lands.lands(land).town().campfires()) {
    const Place at = terrain.InWorld({.x = fire.x(), .z = fire.z()});
    if (terrain.Walkable(at.x, at.z)) {
      world.AddFire(PositionOf(at));
    }
  }
}

void SetBlights(World& world, int land, const Content& content) {
  // Of the ids of each tile's patches, which clients tell apart by them.
  constexpr uint32_t kIds = 1u << 24;
  const WorldGround& ground = world.ground();
  const Terrain& terrain = ground.Of(land);
  const std::size_t tile = &terrain - ground.tiles().data();
  const corruption::Ground* corrupted =
      land < content.world.lands_size()
          ? GroundOf(content.corruption, content.world.lands(land).name())
          : nullptr;
  if (corrupted == nullptr) {
    world.SetBlights({}, tile);
    return;
  }
  const float spawns = corrupted->clear().spawns();
  const Place middle = terrain.middle();
  std::vector<Blights::Circle> clear = {{.middle = middle, .reach = spawns}};
  for (const Gate& gate : Gates()) {
    if (gate.land == land) {
      clear.push_back(
          {.middle = gate.place, .reach = corrupted->clear().gates()});
    }
  }
  for (const auto& [id, monster] : world.monsters()) {
    clear.push_back(
        {.middle = {.x = monster.home_x.metres(), .z = monster.home_z.metres()},
         .reach = spawns});
  }
  for (const auto& [id, npc] : world.townsfolk().all()) {
    clear.push_back({.middle = {.x = npc.x.metres(), .z = npc.z.metres()},
                     .reach = spawns});
  }
  world.SetBlights(
      Blights(*corrupted,
              LandAt(ground.joined() ? JoinedLandOf(content.world, land)
                                     : LandOf(content.world, land),
                     middle),
              std::move(clear), static_cast<uint32_t>(tile) * kIds + 1),
      tile);
}

void SpawnNpcs(World& world, int land, const NpcTable& table) {
  const Terrain& terrain = world.ground().Of(land);
  for (const npcs::Spawn& spawn : table.spawns) {
    if (LandNamed(spawn.land()) != land) {
      continue;
    }
    const npcs::Kind& kind = table.kinds.at(spawn.kind());
    const NpcPlace place = PlaceOf(terrain, spawn);
    // Another terrain seed can put water or a tree at the position.
    if (!terrain.Walkable(
            {.x = place.x, .z = place.z, .storey = place.storey})) {
      LOG(ERROR) << "no " << kind.name() << " at " << place.x << ", " << place.z
                 << ": the ground isn't walkable there";
      continue;
    }
    std::vector<Corner> round;
    if (spawn.has_route() && world.paths() != nullptr) {
      absl::StatusOr<std::vector<Corner>> found =
          RoundOf(spawn, world.ground(), *world.paths());
      if (found.ok()) {
        round = *std::move(found);
      } else {
        LOG(WARNING) << "the " << kind.name() << " at " << place.x << ", "
                     << place.z << " stays there: " << found.status().message();
      }
    }
    std::map<uint32_t, uint32_t> sells;
    for (const npcs::Ware& ware : kind.sells()) {
      sells[ware.item()] = ware.price();
    }
    world.Spawn(
        Npc{.name = kind.name(),
            .kind = kind.id(),
            .x = place.x,
            .z = place.z,
            .storey = place.storey,
            .yaw = place.yaw,
            .talks = kind.talks(),
            .teaches = {kind.teaches().begin(), kind.teaches().end()},
            .sells = std::move(sells),
            .pace = spawn.route().pace() > 0.0f ? spawn.route().pace() : kPace,
            .round = std::move(round),
            .rest = std::chrono::milliseconds(spawn.route().rest_ms()),
            .heading = place.yaw});
  }
}

}  // namespace nanommo
