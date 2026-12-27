#ifndef NANOMMO_COMMON_CONTENT_RESOURCES_H_
#define NANOMMO_COMMON_CONTENT_RESOURCES_H_

#include <cstdint>
#include <map>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"

#include "common/content/items.h"
#include "common/content/resources.pb.h"
#include "common/content/scatter.h"
#include "common/content/world.pb.h"
#include "common/terrain/terrain.h"

namespace nanommo {

using ResourceTable = std::map<uint32_t, resources::Resource>;

/// Keyed by id.
absl::StatusOr<ResourceTable> ParseResources(std::string_view text);

/// Checks the references to the other files, but for the poses.
absl::Status CheckResources(const ResourceTable& resources,
                            const ItemTable& items, const world::World& world);

/// nullptr for a plant that is scenery.
const resources::Resource* ResourceOf(const ResourceTable& resources,
                                      std::string_view biome,
                                      std::string_view plant);

/// The item with the tool of that kind that has the lowest id, or nullptr.
const items::Item* FirstToolOf(const ItemTable& items, std::string_view kind);

/// Tool.speed, or 1 if unset.
float SpeedOf(const items::Item& tool);

/// A plant of a land that a player can harvest.
struct ResourceNode {
  /// Unique over all lands, since a World can hold several. Never 0.
  uint32_t id = 0;
  const resources::Resource* resource = nullptr;
  /// Index into the biome's plants.
  int plant = 0;
  Sprout at;
};

/// The nodes of a land, which the server and the clients both derive from the
/// seed. The server sends the ids of those that are harvested, and nothing for
/// the others. Clients leave out the nodes that their scenery is in the way of.
///
/// ```
///   id   31       24 23                        0
///       +-----------+---------------------------+
///       | growth    | cell of Scatter, by rows  |
///       +-----------+---------------------------+
///         from 1, over the lands, the resources by id and their `grows`
/// ```
class ResourceNodes {
 public:
  /// Refers to the terrain and the resources. `land` is an index into Lands().
  ResourceNodes(const Terrain& terrain, int land,
                const ResourceTable& resources);

  /// nullopt if no node has the id.
  std::optional<ResourceNode> Find(uint32_t id) const;

  /// By id. Empty for a plant that is scenery. See Scatter::In().
  std::vector<ResourceNode> Of(int plant,
                               Scatter::Room room = Scatter::Everywhere) const;

  bool Harvests(int plant) const;
  /// Of another land.
  bool Harvests(const world::Biome& biome, const world::Plant& plant) const;

 private:
  struct Kind {
    uint32_t growth = 0;
    const resources::Resource* resource = nullptr;
    int plant = 0;
    Scatter scatter;
  };

  std::optional<ResourceNode> In(const Kind& kind, int i, int j,
                                 Scatter::Room room) const;

  const Terrain& terrain_;
  const ResourceTable& resources_;
  std::vector<Kind> kinds_;
};

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_RESOURCES_H_
