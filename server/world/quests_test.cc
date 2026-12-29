#include "server/world/quests.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include "absl/status/statusor.h"

#include "common/content/content.h"
#include "common/content/quests.h"
#include "common/terrain/coordinate.h"
#include "common/terrain/lands.h"
#include "common/terrain/paths.h"
#include "common/terrain/terrain.h"

namespace {

using nanommo::Position;

bool HasAWay(const nanommo::Terrain& terrain, nanommo::Paths& paths,
             Position from, const nanommo::quests::Visit& visit) {
  for (const float down : {0.0f, -2.0f, 2.0f}) {
    for (const float across : {0.0f, -2.0f, 2.0f}) {
      const std::optional<Position> to =
          terrain.Standing({.x = visit.x() + across, .z = visit.z() + down});
      const std::vector<Position> way =
          to ? paths.Route(terrain, from, *to) : std::vector<Position>();
      if (!way.empty() && std::hypot(way.back().x.metres() - visit.x(),
                                     way.back().z.metres() - visit.z()) <
                              nanommo::RadiusOf(visit)) {
        return true;
      }
    }
  }
  return false;
}

void WalkFromTheGiver(const nanommo::Content& content, int land,
                      uint32_t seed) {
  const std::string& name = content.world.lands(land).name();
  const nanommo::Terrain terrain(seed + nanommo::Lands()[land].seed,
                                 nanommo::ShapeOf(content.world, land));
  nanommo::Paths paths(terrain);
  for (const auto& [id, quest] : content.quests) {
    const auto giver = std::ranges::find_if(
        content.npcs.spawns, [&](const nanommo::npcs::Spawn& spawn) {
          return spawn.kind() == quest.giver() && spawn.land() == name;
        });
    if (giver == content.npcs.spawns.end()) {
      continue;
    }
    const std::optional<Position> from =
        terrain.Standing({.x = giver->x(), .z = giver->z()});
    ASSERT_TRUE(from) << quest.name();
    for (const nanommo::quests::Visit& visit : quest.visit()) {
      if (visit.land() == name) {
        EXPECT_TRUE(HasAWay(terrain, paths, *from, visit))
            << quest.name() << ", " << visit.where() << ", seed " << seed;
      }
    }
  }
}

}  // namespace

TEST(Quests, SendPlayersToPlacesWithAWayOnFoot) {
  const absl::StatusOr<nanommo::Content> content =
      nanommo::ReadContent(NANOMMO_CONTENT);
  ASSERT_TRUE(content.ok()) << content.status();
  for (const char* name : {"Meadows", "Ashlands"}) {
    for (const uint32_t seed : {1u, 2u, 42u}) {
      WalkFromTheGiver(*content, nanommo::LandNamed(name), seed);
    }
  }
}
