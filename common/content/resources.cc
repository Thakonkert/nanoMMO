#include "common/content/resources.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "absl/strings/str_cat.h"

#include "common/content/checks.h"
#include "common/content/text.h"
#include "common/content/world.h"

namespace nanommo {

namespace {

constexpr int kCellBits = 24;
constexpr uint32_t kCells = 1u << kCellBits;
constexpr uint32_t kMostGrowths = 255;

uint32_t GrowthsIn(const ResourceTable& resources, std::string_view biome) {
  uint32_t growths = 0;
  for (const auto& [id, resource] : resources) {
    growths += static_cast<uint32_t>(
        std::ranges::count(resource.grows(), biome, &resources::Growth::biome));
  }
  return growths;
}

absl::Status CheckResource(const resources::Resource& resource) {
  const auto refuse = [&resource](const auto&... why) {
    return absl::InvalidArgumentError(
        absl::StrCat(resource.name(), " ", why...));
  };
  if (resource.name().empty()) {
    return absl::InvalidArgumentError(
        absl::StrCat("resource ", resource.id(), " has no name"));
  }
  if (resource.level() == 0) {
    return refuse("has no level");
  }
  if (!(resource.seconds() > 0.0f)) {
    return refuse("takes no time");
  }
  if (resource.regrows_seconds() == 0) {
    return refuse("takes no time to be back");
  }
  if (!(resource.stub() >= 0.0f && resource.stub() < 1.0f)) {
    return refuse("leaves a stub of ", resource.stub(),
                  ", which goes from 0 to below 1");
  }
  if (resource.grows().empty()) {
    return refuse("grows nowhere");
  }
  if (resource.yields().empty()) {
    return refuse("yields nothing");
  }
  for (const resources::Produce& yield : resource.yields()) {
    if (!(yield.chance() >= 0.0f && yield.chance() <= 1.0f)) {
      return refuse("yields item ", yield.item(), " with a chance of ",
                    yield.chance(), ", which goes from 0 to 1");
    }
    if (std::max(yield.least(), 1u) > std::max(yield.most(), 1u)) {
      return refuse("yields from ", yield.least(), " to ", yield.most(),
                    " of item ", yield.item());
    }
  }
  return absl::OkStatus();
}

}  // namespace

absl::StatusOr<ResourceTable> ParseResources(std::string_view text) {
  resources::Resources file;
  if (absl::Status parsed = ParseText(text, file); !parsed.ok()) {
    return parsed;
  }
  absl::StatusOr<ResourceTable> by_id = ById(file.resources());
  if (!by_id.ok()) {
    return by_id.status();
  }
  for (const auto& [id, resource] : *by_id) {
    if (absl::Status checked = CheckResource(resource); !checked.ok()) {
      return checked;
    }
  }
  return by_id;
}

absl::Status CheckResources(const ResourceTable& resources,
                            const ItemTable& items, const world::World& world) {
  uint32_t growths = 0;
  for (const world::Land& land : world.lands()) {
    growths += GrowthsIn(resources, land.biome());
  }
  if (growths > kMostGrowths) {
    return absl::InvalidArgumentError(
        absl::StrCat("the resources grow as ", growths,
                     " plants over all lands, of ", kMostGrowths, " at most"));
  }
  std::set<std::pair<std::string_view, std::string_view>> taken;
  for (const auto& [id, resource] : resources) {
    const auto refuse = [&resource](const auto&... why) {
      return absl::InvalidArgumentError(
          absl::StrCat(resource.name(), " ", why...));
    };
    for (const resources::Produce& yield : resource.yields()) {
      const auto item = items.by_id.find(yield.item());
      if (item == items.by_id.end()) {
        return refuse("yields an item ", yield.item(),
                      " that isn't in the items file");
      }
      if (std::max(yield.most(), 1u) > StackSize(item->second)) {
        return refuse("yields ", yield.most(), " of the ", item->second.name(),
                      ", which don't fit in a slot");
      }
    }
    if (!resource.tool().empty() &&
        FirstToolOf(items, resource.tool()) == nullptr) {
      return refuse("takes a tool \"", resource.tool(),
                    "\", which none of the items is");
    }
    for (const resources::Growth& growth : resource.grows()) {
      const auto biome = std::ranges::find(world.biomes(), growth.biome(),
                                           &world::Biome::name);
      if (biome == world.biomes().end()) {
        return refuse("grows in a biome \"", growth.biome(),
                      "\" that isn't in the world file");
      }
      const auto plant = std::ranges::find(biome->plants(), growth.plant(),
                                           &world::Plant::name);
      if (plant == biome->plants().end()) {
        return refuse("grows as \"", growth.plant(),
                      "\", which is none of the plants of the ", growth.biome(),
                      " biome");
      }
      // The server doesn't know where the clients' brooks run.
      if (plant->inland()) {
        return refuse("grows as \"", growth.plant(),
                      "\", which is inland and can't be harvested");
      }
      if (!taken.emplace(growth.biome(), growth.plant()).second) {
        return refuse("grows as \"", growth.plant(), "\" in the ",
                      growth.biome(), " biome, as another resource does");
      }
    }
  }
  return absl::OkStatus();
}

const resources::Resource* ResourceOf(const ResourceTable& resources,
                                      std::string_view biome,
                                      std::string_view plant) {
  for (const auto& [id, resource] : resources) {
    for (const resources::Growth& growth : resource.grows()) {
      if (growth.biome() == biome && growth.plant() == plant) {
        return &resource;
      }
    }
  }
  return nullptr;
}

const items::Item* FirstToolOf(const ItemTable& items, std::string_view kind) {
  for (const auto& [id, item] : items.by_id) {
    if (item.has_tool() && item.tool().kind() == kind) {
      return &item;
    }
  }
  return nullptr;
}

float SpeedOf(const items::Item& tool) {
  return tool.tool().speed() > 0.0f ? tool.tool().speed() : 1.0f;
}

ResourceNodes::ResourceNodes(const Terrain& terrain, int land,
                             const ResourceTable& resources)
    : terrain_(terrain), resources_(resources) {
  uint32_t number = 0;
  for (int before = 0; before < land; ++before) {
    number += GrowthsIn(resources, BiomeOf(before).name());
  }
  const world::Biome& biome = BiomeOf(land);
  for (const auto& [id, resource] : resources) {
    for (const resources::Growth& growth : resource.grows()) {
      if (growth.biome() != biome.name()) {
        continue;
      }
      ++number;
      const auto plant = std::ranges::find(biome.plants(), growth.plant(),
                                           &world::Plant::name);
      if (plant != biome.plants().end()) {
        kinds_.push_back(
            {.growth = number,
             .resource = &resource,
             .plant = static_cast<int>(plant - biome.plants().begin()),
             .scatter = Scatter(terrain, *plant)});
      }
    }
  }
}

std::optional<ResourceNode> ResourceNodes::Find(uint32_t id) const {
  const auto kind = std::ranges::find(kinds_, id >> kCellBits, &Kind::growth);
  if (kind == kinds_.end()) {
    return std::nullopt;
  }
  const auto cell = static_cast<int>(id % kCells);
  const int across = kind->scatter.across();
  if (cell >= across * across) {
    return std::nullopt;
  }
  return In(*kind, cell % across, cell / across, Scatter::Everywhere);
}

std::vector<ResourceNode> ResourceNodes::Of(int plant,
                                            Scatter::Room room) const {
  std::vector<ResourceNode> nodes;
  const auto kind = std::ranges::find(kinds_, plant, &Kind::plant);
  if (kind == kinds_.end()) {
    return nodes;
  }
  const int across = kind->scatter.across();
  for (int j = 0; j < across; ++j) {
    for (int i = 0; i < across; ++i) {
      if (const std::optional<ResourceNode> node = In(*kind, i, j, room)) {
        nodes.push_back(*node);
      }
    }
  }
  return nodes;
}

bool ResourceNodes::Harvests(int plant) const {
  return std::ranges::contains(kinds_, plant, &Kind::plant);
}

bool ResourceNodes::Harvests(const world::Biome& biome,
                             const world::Plant& plant) const {
  return ResourceOf(resources_, biome.name(), plant.name()) != nullptr;
}

std::optional<ResourceNode> ResourceNodes::In(const Kind& kind, int i, int j,
                                              Scatter::Room room) const {
  const world::Plant& plant = kind.scatter.plant();
  // Past the furthest, so that a place without trees counts as too far.
  const float far = std::max(plant.nearest(), plant.furthest()) + 1.0f;
  const std::optional<Sprout> at = kind.scatter.In(
      i, j,
      [this, far](float x, float z) { return terrain_.FromTrunks(x, z, far); },
      room);
  if (!at) {
    return std::nullopt;
  }
  return ResourceNode{
      .id = kind.growth << kCellBits |
            static_cast<uint32_t>(j * kind.scatter.across() + i),
      .resource = kind.resource,
      .plant = kind.plant,
      .at = *at};
}

}  // namespace nanommo
