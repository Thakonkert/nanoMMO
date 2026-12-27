#include "common/content/resources.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/terrain/lands.h"

namespace {

using nanommo::Content;
using nanommo::ResourceNode;
using nanommo::ResourceNodes;
using nanommo::Terrain;
using nanommo::resources::Resource;

const Content& GamesContent() {
  static const Content content = *nanommo::ReadContent(NANOMMO_CONTENT);
  return content;
}

std::string Parsed(const std::string& fields) {
  return std::string(nanommo::ParseResources(
                         R"pb(resources { id: 1 name: "Quartz Cluster" level: 1
                                          seconds: 4
                                          regrows_seconds: 60
                         )pb" +
                         fields + "}")
                         .status()
                         .message());
}

constexpr char kGrows[] = "grows { biome: \"meadows\" plant: \"quartz\" } ";
constexpr char kYields[] = "yields { item: 57 } ";

TEST(Resources, TakesOneThatIsWhole) {
  EXPECT_EQ(Parsed(std::string(kGrows) + kYields), "");
}

TEST(Resources, RefusesOneThatIsNot) {
  EXPECT_EQ(Parsed(kYields), "Quartz Cluster grows nowhere");
  EXPECT_EQ(Parsed(kGrows), "Quartz Cluster yields nothing");
  EXPECT_EQ(Parsed(std::string(kGrows) + kYields + "stub: 1"),
            "Quartz Cluster leaves a stub of 1, which goes from 0 to below 1");
  EXPECT_EQ(Parsed(std::string(kGrows) + "yields { item: 57 chance: 1.5 }"),
            "Quartz Cluster yields item 57 with a chance of 1.5, which goes "
            "from 0 to 1");
  EXPECT_EQ(
      Parsed(std::string(kGrows) + "yields { item: 57 least: 3 most: 2 }"),
      "Quartz Cluster yields from 3 to 2 of item 57");
}

std::string Refusal(const std::function<void(Resource&)>& change) {
  Content content = GamesContent();
  change(content.resources.at(1));
  return std::string(nanommo::CheckContent(content).message());
}

TEST(Resources, RefersToTheOtherFiles) {
  EXPECT_EQ(Refusal([](Resource&) {}), "");
  EXPECT_EQ(Refusal([](Resource& quartz) {
              quartz.mutable_yields(0)->set_item(999);
            }),
            "Quartz Cluster yields an item 999 that isn't in the items file");
  EXPECT_EQ(Refusal([](Resource& quartz) { quartz.set_tool("spoon"); }),
            "Quartz Cluster takes a tool \"spoon\", which none of the items "
            "is");
  EXPECT_EQ(Refusal([](Resource& quartz) {
              quartz.mutable_grows(0)->set_biome("moon");
            }),
            "Quartz Cluster grows in a biome \"moon\" that isn't in the world "
            "file");
  EXPECT_EQ(Refusal([](Resource& quartz) {
              quartz.mutable_grows(0)->set_plant("palm");
            }),
            "Quartz Cluster grows as \"palm\", which is none of the plants of "
            "the meadows biome");
  EXPECT_EQ(Refusal([](Resource& quartz) {
              quartz.mutable_grows(0)->set_plant("bulrush");
            }),
            "Quartz Cluster grows as \"bulrush\", which is inland and can't be "
            "harvested");
  EXPECT_EQ(
      Refusal([](Resource& quartz) { *quartz.add_grows() = quartz.grows(0); }),
      "Quartz Cluster grows as \"quartz\" in the meadows biome, as "
      "another resource does");
  EXPECT_EQ(Refusal([](Resource& quartz) { quartz.set_pose(999); }),
            "Quartz Cluster has the pose 999, which needs to be a skill with a "
            "cast_ms");
}

TEST(Resources, ChangeWhatTheClientHasToAgreeOn) {
  const uint64_t hash = nanommo::ClientHash(GamesContent());
  const auto with = [](const std::string& plant, float spacing) {
    Content content = GamesContent();
    for (nanommo::world::Biome& biome : *content.world.mutable_biomes()) {
      for (nanommo::world::Plant& each : *biome.mutable_plants()) {
        if (each.name() == plant) {
          each.set_spacing(spacing);
        }
      }
    }
    return nanommo::ClientHash(content);
  };
  EXPECT_EQ(with("poppy", 9.0f), hash);
  EXPECT_NE(with("quartz", 9.0f), hash);
}

class EachLandsNodes : public testing::TestWithParam<int> {
 protected:
  EachLandsNodes()
      : terrain_(1 + nanommo::Lands()[GetParam()].seed,
                 nanommo::ShapeOf(GamesContent().world, GetParam())),
        biome_(nanommo::BiomeOf(GetParam())),
        nodes_(terrain_, GetParam(), GamesContent().resources) {}

  Terrain terrain_;
  const nanommo::world::Biome& biome_;
  ResourceNodes nodes_;
};

TEST_P(EachLandsNodes, AreFoundByTheirIds) {
  std::map<uint32_t, int> ids;
  for (int plant = 0; plant < biome_.plants_size(); ++plant) {
    const std::vector<ResourceNode> grown = nodes_.Of(plant);
    EXPECT_EQ(nodes_.Harvests(plant), !grown.empty())
        << biome_.plants(plant).name();
    for (const ResourceNode& node : grown) {
      ++ids[node.id];
      const std::optional<ResourceNode> found = nodes_.Find(node.id);
      ASSERT_TRUE(found);
      EXPECT_EQ(found->resource, node.resource);
      EXPECT_EQ(found->plant, plant);
      EXPECT_EQ(found->at.x, node.at.x);
      EXPECT_EQ(found->at.z, node.at.z);
      EXPECT_EQ(found->at.tint, node.at.tint);
    }
  }
  EXPECT_FALSE(ids.contains(0));
  EXPECT_TRUE(std::ranges::all_of(
      ids, [](const auto& entry) { return entry.second == 1; }));
  EXPECT_FALSE(nodes_.Find(0));
  EXPECT_FALSE(nodes_.Find(0xFFFFFFFF));
}

TEST_P(EachLandsNodes, KeepToTheHabitatOfTheirPlant) {
  for (int plant = 0; plant < biome_.plants_size(); ++plant) {
    const nanommo::world::Plant& kind = biome_.plants(plant);
    for (const ResourceNode& node : nodes_.Of(plant)) {
      const float height = terrain_.Height(node.at.x, node.at.z);
      ASSERT_GE(height, kind.lowest()) << kind.name();
      ASSERT_LE(height, kind.highest()) << kind.name();
      const float tree = terrain_.FromTrunks(node.at.x, node.at.z, 20.0f);
      ASSERT_GE(tree, kind.nearest()) << kind.name();
      if (kind.furthest() > 0.0f) {
        ASSERT_LE(tree, kind.furthest()) << kind.name();
      }
    }
  }
}

INSTANTIATE_TEST_SUITE_P(Resources, EachLandsNodes,
                         testing::Values(0, 1, 2, 4));

TEST(Resources, HaveNodesWithIdsOverAllLands) {
  std::set<uint32_t> plants;
  std::size_t kinds = 0;
  for (int land = 0; land < std::ssize(nanommo::Lands()); ++land) {
    const Terrain terrain(1 + nanommo::Lands()[land].seed,
                          nanommo::ShapeOf(GamesContent().world, land));
    const ResourceNodes nodes(terrain, land, GamesContent().resources);
    for (int plant = 0; plant < nanommo::BiomeOf(land).plants_size(); ++plant) {
      const std::vector<ResourceNode> grown = nodes.Of(plant);
      kinds += grown.empty() ? 0 : 1;
      for (const ResourceNode& node : grown) {
        plants.insert(node.id >> 24);
      }
    }
  }
  EXPECT_GT(kinds, 0u);
  EXPECT_EQ(plants.size(), kinds);
}

TEST(Resources, MeasureToTheNearestTrunk) {
  const Terrain terrain(1 + nanommo::Lands()[0].seed,
                        nanommo::ShapeOf(GamesContent().world, 0));
  constexpr float kFar = 9.0f;
  for (float x = -200.0f; x < 200.0f; x += 17.0f) {
    for (float z = -200.0f; z < 200.0f; z += 17.0f) {
      float nearest = kFar;
      for (const nanommo::Tree& tree : terrain.trees()) {
        nearest = std::min(
            nearest, std::hypot(tree.x - x, tree.z - z) -
                         (Terrain::TrunkReach(tree) - Terrain::kTrunk / 2.0f));
      }
      ASSERT_FLOAT_EQ(terrain.FromTrunks(x, z, kFar), nearest);
    }
  }
}

}  // namespace
