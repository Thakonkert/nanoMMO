#include "server/world/barriers.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "common/content/campus.h"
#include "common/protocol/messages.h"
#include "common/protocol/positions.h"
#include "server/world/field.h"
#include "server/world/monsters.h"
#include "server/world/scene.h"
#include "server/world/units.h"

namespace nanommo {

namespace {

Column ColliderAt(Position at, float girth, bool barrier) {
  return {.at = PlaceOf(at), .radius = girth, .hexagon = barrier};
}

// The place next to a column for a player who was inside.
Position Beside(const Column& column, Position at) {
  // Meters, clear of the rounding of positions in snapshots.
  constexpr float kClear = 0.05f;
  const float edge = column.radius + Storeys::kBody + kClear;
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

}  // namespace

void Barriers::Raise(const campus::Point& point, uint32_t faction) {
  entt::registry& units = field_.units();
  std::vector<entt::entity> old;
  units.view<const Shields>().each(
      [&](entt::entity unit, const Shields& shields) {
        if (shields.point == point.id()) {
          old.push_back(unit);
        }
      });
  for (const entt::entity unit : old) {
    field_.Destroy(unit);
  }
  const auto& kinds = scene_.content().monsters.kinds;
  if (const auto kind = kinds.find(point.barrier()); kind != kinds.end()) {
    const entt::entity unit = field_.Add(
        scene_.NextUnit(),
        TowerOf(kind->second,
                {.x = point.x(), .z = point.z(), .storey = point.storey()}),
        faction);
    units.emplace<Shields>(unit, point.id());
  }
  Enclose();
}

void Barriers::Break() {
  entt::registry& units = field_.units();
  std::vector<entt::entity> broken;
  units.view<const Tower, const Shields>(entt::exclude<Razed>)
      .each([&](entt::entity unit, const Tower& barrier, const Shields&) {
        if (barrier.health <= 0) {
          broken.push_back(unit);
        }
      });
  if (broken.empty()) {
    return;
  }
  for (const entt::entity unit : broken) {
    units.emplace<Razed>(unit);
    const campus::Point* standard =
        PointOf(scene_.content().campus, units.get<Shields>(unit).point);
    const auto& factions = scene_.content().factions;
    const auto taker = factions.find(Taker(units.get<Contest>(unit)));
    if (standard != nullptr && taker != factions.end()) {
      // Translators: $0 is the faction that did it, as "Fortuna", and $1 a
      // standard in Campus Martius, as "Eagle", whose boss was behind it.
      scene_.TellAll(Msg("$0 has broken the barrier of the $1.",
                         Of(taker->second), Of(*standard)),
                     protocol::CHANNEL_LAND);
    }
  }
  Enclose();
}

void Barriers::Restore(std::chrono::nanoseconds time) {
  entt::registry& units = field_.units();
  std::vector<entt::entity> due;
  units.view<Tower, const Shields, const Razed>().each(
      [&](entt::entity unit, Tower& barrier, const Shields& shields) {
        const Monster* boss = field_.Boss(shields.point);
        const bool well = boss != nullptr && boss->motion != Motion::kDead &&
                          boss->health == boss->max_health;
        barrier.quiet = well ? barrier.quiet + time : barrier.quiet.zero();
        if (barrier.quiet >= Field::kMends) {
          due.push_back(unit);
        }
      });
  if (due.empty()) {
    return;
  }
  for (const entt::entity unit : due) {
    Tower& barrier = units.get<Tower>(unit);
    barrier.health = barrier.max_health;
    barrier.quiet = {};
    units.get<Contest>(unit).by_faction.clear();
    units.remove<Razed>(unit);
  }
  Enclose();
}

void Barriers::Enclose() {
  Built built;
  const entt::registry& units = field_.units();
  units.view<const Tower>().each([&](entt::entity unit, const Tower& tower) {
    if (!units.all_of<Shields, Razed>(unit)) {
      built.columns.push_back(
          ColliderAt(At(tower), tower.girth, units.all_of<Shields>(unit)));
    }
  });
  for (auto& [id, player] : scene_.players()) {
    for (const Column& column : built.columns) {
      MoveTo(player, Beside(column, At(player)));
    }
  }
  scene_.Build(std::move(built));
}

Built BarriersIn(const protocol::World& seen, const MonsterTable& monsters) {
  Built built;
  for (const protocol::Monster& monster : seen.monsters()) {
    const auto kind = monsters.kinds.find(monster.kind());
    if (kind == monsters.kinds.end()) {
      continue;
    }
    // The stump of a tower stays.
    const monsters::Look& look = kind->second.look();
    if (look.tower() ||
        (look.barrier() && monster.motion() != protocol::MOTION_DEAD)) {
      built.columns.push_back(ColliderAt(
          PositionOf(monster), kind->second.fight().girth(), look.barrier()));
    }
  }
  return built;
}

}  // namespace nanommo
