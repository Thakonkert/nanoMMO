#include "client/scenery/standards.h"

#include <cstdint>
#include <map>
#include <vector>

namespace nanommo {

namespace {

constexpr Color kNobodys{181, 162, 151, 255};

}  // namespace

std::vector<Banner> Banners(
    const campus::Campus& campus, const protocol::Battle& battle,
    const std::map<uint32_t, factions::Faction>& factions) {
  std::vector<Banner> banners;
  for (const campus::Point& point : campus.points()) {
    const auto held = battle.points().find(point.id());
    const uint32_t holder = held != battle.points().end() ? held->second : 0;
    const auto faction = factions.find(holder);
    banners.push_back(
        {.point = point.id(),
         .x = point.x(),
         .z = point.z(),
         .holder = holder,
         .color = faction != factions.end() ? GetColor(faction->second.color())
                                            : kNobodys,
         .emblem = faction != factions.end() ? faction->second.emblem()
                                             : factions::EMBLEM_NONE});
  }
  return banners;
}

}  // namespace nanommo
