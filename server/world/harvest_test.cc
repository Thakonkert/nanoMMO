#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "absl/status/status.h"
#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/continent.h"
#include "common/content/resources.h"
#include "common/protocol/drops.h"
#include "common/terrain/ground.h"
#include "common/terrain/lands.h"
#include "common/terrain/terrain.h"
#include "server/net/shown.h"
#include "server/world/world.h"

namespace {

using nanommo::Content;
using nanommo::ResourceNode;
using nanommo::World;

constexpr std::chrono::milliseconds kTick(50);

constexpr uint32_t kPickaxe = 55;
constexpr uint32_t kQuartzPickaxe = 56;
constexpr uint32_t kQuartz = 57;
constexpr uint32_t kFoxglove = 60;

class Harvests : public testing::Test {
 protected:
  Harvests()
      : content_(std::make_shared<const Content>(
            *nanommo::ReadContent(NANOMMO_CONTENT))),
        world_(1,
               nanommo::Terrain(1 + nanommo::Lands()[0].seed,
                                nanommo::ShapeOf(content_->world, 0)),
               content_),
        nodes_(world_.terrain(), 0, content_->resources) {}

  ResourceNode Node(const std::string& plant) const {
    const nanommo::world::Biome& biome = nanommo::BiomeOf(0);
    for (int i = 0; i < biome.plants_size(); ++i) {
      if (biome.plants(i).name() != plant) {
        continue;
      }
      for (const ResourceNode& node : nodes_.Of(i)) {
        if (world_.terrain().Placed(Beside(node))) {
          return node;
        }
      }
    }
    ADD_FAILURE() << "no " << plant;
    return {};
  }

  static nanommo::Position Beside(const ResourceNode& node, float east = 1.0f) {
    return {.x = node.at.x + east, .z = node.at.z};
  }

  void Join(uint32_t id, nanommo::Position at,
            const std::vector<uint32_t>& items = {}) {
    nanommo::Player player{.name = "alice", .x = at.x, .z = at.z};
    for (const uint32_t item : items) {
      Put(player, item, 1);
    }
    world_.Join(id, std::move(player));
  }

  void Put(nanommo::Player& player, uint32_t item, uint32_t count) const {
    nanommo::items::Stack stack;
    stack.set_item(item);
    stack.set_count(count);
    player.inventory.Add(content_->items, stack);
  }

  uint32_t Has(uint32_t id, uint32_t item) const {
    uint32_t count = 0;
    for (const auto& [slot, stack] :
         world_.players().at(id).inventory.items().bag()) {
      count += stack.item() == item ? nanommo::CountOf(stack) : 0;
    }
    return count;
  }

  std::chrono::milliseconds UntilDone(uint32_t id) {
    std::chrono::milliseconds took{0};
    while (world_.players().at(id).harvest.node != 0 &&
           took < std::chrono::seconds(30)) {
      world_.Step(kTick);
      took += kTick;
    }
    return took;
  }

  std::vector<std::string> Told() {
    std::vector<std::string> told;
    for (const nanommo::Notice& notice : world_.TakeNotices()) {
      told.push_back(notice.text);
    }
    return told;
  }

  std::string Refusal(uint32_t id, uint32_t node) {
    return std::string(world_.professions().Harvest(id, node).message());
  }

  std::shared_ptr<const Content> content_;
  World world_;
  nanommo::ResourceNodes nodes_;
};

TEST_F(Harvests, APickaxeMinesQuartzSwingBySwing) {
  const ResourceNode quartz = Node("quartz");
  Join(1, Beside(quartz), {kPickaxe});
  ASSERT_EQ(Refusal(1, quartz.id), "");
  EXPECT_EQ(Refusal(1, quartz.id), "");

  const nanommo::Player& player = world_.players().at(1);
  EXPECT_EQ(player.harvest.takes, 5);
  EXPECT_EQ(nanommo::ToProtocol(1, player).weapon(), kPickaxe);
  EXPECT_EQ(nanommo::ToProtocol(1, player).harvesting(), quartz.id);
  EXPECT_NE(nanommo::MainHandOf(player), kPickaxe);
  world_.Step(std::chrono::milliseconds(900));
  world_.Step(kTick);
  const nanommo::protocol::World you =
      nanommo::YouIn(1, player, 1, 0, std::nullopt);
  EXPECT_EQ(you.harvesting().done(), 950u);
  EXPECT_EQ(you.harvesting().takes(), 4500u);

  UntilDone(1);
  EXPECT_GE(Has(1, kQuartz), 1u);
  EXPECT_LE(Has(1, kQuartz), 3u);
  EXPECT_EQ(player.professions.at(nanommo::recipes::MINING), 20u);
  EXPECT_TRUE(world_.professions().harvested().Has(quartz.id));
  EXPECT_FALSE(nanommo::YouIn(1, player, 1, 0, std::nullopt).has_harvesting());

  const std::vector<nanommo::Event> events = world_.TakeEvents();
  const auto harvest =
      std::ranges::find(events, nanommo::Event::Kind::kHarvest,
                        [](const nanommo::Event& event) { return event.kind; });
  ASSERT_NE(harvest, events.end());
  EXPECT_EQ(harvest->item, kQuartz);
  EXPECT_EQ(harvest->count, Has(1, kQuartz));
}

TEST_F(Harvests, GrowBack) {
  const ResourceNode quartz = Node("quartz");
  Join(1, Beside(quartz), {kPickaxe});
  ASSERT_EQ(Refusal(1, quartz.id), "");
  UntilDone(1);
  EXPECT_EQ(Refusal(1, quartz.id), "That hasn't grown back yet.");
  world_.Step(std::chrono::seconds(239));
  EXPECT_TRUE(world_.professions().harvested().Has(quartz.id));
  world_.Step(std::chrono::seconds(1));
  EXPECT_FALSE(world_.professions().harvested().Has(quartz.id));
  EXPECT_EQ(Refusal(1, quartz.id), "");
}

TEST_F(Harvests, PickPlantsWithBareHands) {
  const ResourceNode foxglove = Node("foxglove");
  Join(1, Beside(foxglove));
  ASSERT_EQ(Refusal(1, foxglove.id), "");
  EXPECT_EQ(world_.players().at(1).harvest.tool, 0u);
  UntilDone(1);
  EXPECT_GE(Has(1, kFoxglove), 1u);
  EXPECT_EQ(world_.players().at(1).professions.at(nanommo::recipes::HERBALISM),
            15u);
}

TEST_F(Harvests, NeedTheToolTheLevelTheReachAndRoom) {
  const ResourceNode quartz = Node("quartz");
  Join(1, Beside(quartz));
  EXPECT_EQ(Refusal(1, quartz.id), "You need a Pickaxe to harvest that.");
  EXPECT_EQ(Refusal(1, 0xFFFFFFFF), "There's nothing there.");

  Join(2, Beside(quartz, nanommo::kGatherReach + 0.5f), {kPickaxe});
  EXPECT_EQ(Refusal(2, quartz.id), "You're too far away to harvest that.");

  Join(3, Beside(quartz), {kPickaxe});
  nanommo::Player full = world_.players().at(3);
  for (uint32_t slot = 0; slot < nanommo::kBagSlots; ++slot) {
    Put(full, kPickaxe, 1);
  }
  world_.Join(3, std::move(full));
  EXPECT_EQ(Refusal(3, quartz.id),
            "Your bag is full. Make room for a Quartz Shard first.");
}

TEST_F(Harvests, ABetterToolAndLevelAreFaster) {
  const ResourceNode quartz = Node("quartz");
  Join(1, Beside(quartz), {kPickaxe, kQuartzPickaxe});
  nanommo::Player master = world_.players().at(1);
  ASSERT_EQ(Refusal(1, quartz.id), "");
  EXPECT_EQ(world_.players().at(1).harvest.tool, kQuartzPickaxe);
  EXPECT_EQ(world_.players().at(1).harvest.takes, 4);

  master.professions[nanommo::recipes::MINING] = 1'000'000;
  world_.Join(2, std::move(master));
  ASSERT_EQ(Refusal(2, quartz.id), "");
  EXPECT_LT(world_.players().at(2).harvest.takes, 4);
}

TEST_F(Harvests, GoToWhoeverIsDoneFirst) {
  const ResourceNode quartz = Node("quartz");
  Join(1, Beside(quartz), {kQuartzPickaxe});
  Join(2, Beside(quartz), {kPickaxe});
  ASSERT_EQ(Refusal(1, quartz.id), "");
  ASSERT_EQ(Refusal(2, quartz.id), "");
  UntilDone(1);
  UntilDone(2);
  EXPECT_GE(Has(1, kQuartz), 1u);
  EXPECT_EQ(Has(2, kQuartz), 0u);
  EXPECT_EQ(std::ranges::count(Told(), "Somebody else harvested that first."),
            1);
}

TEST_F(Harvests, EndWhenThePlayerWalksOff) {
  const ResourceNode quartz = Node("quartz");
  Join(1, Beside(quartz), {kPickaxe});
  ASSERT_EQ(Refusal(1, quartz.id), "");
  world_.SetInput(1, 1.0f, 0.0f, false);
  EXPECT_LE(UntilDone(1), std::chrono::milliseconds(950));
  EXPECT_EQ(Has(1, kQuartz), 0u);
  EXPECT_FALSE(world_.professions().harvested().Has(quartz.id));
}

TEST_F(Harvests, EndWhenThePlayerBurnsToDeath) {
  const ResourceNode quartz = Node("quartz");
  const nanommo::Position at = Beside(quartz);
  nanommo::Player alice{.name = "alice", .x = at.x, .z = at.z, .health = 1};
  Put(alice, kPickaxe, 1);
  alice.burning = std::chrono::seconds(3);
  alice.burn = 5;
  world_.Join(1, std::move(alice));
  ASSERT_EQ(Refusal(1, quartz.id), "");
  for (int i = 0; i < 40; ++i) {
    world_.Step(kTick);
  }
  ASSERT_EQ(world_.players().at(1).motion, nanommo::Motion::kDead);
  EXPECT_EQ(world_.players().at(1).harvest.node, 0u);
}

class JoinedHarvests : public testing::Test {
 protected:
  JoinedHarvests()
      : content_(std::make_shared<const Content>(
            *nanommo::ReadContent(NANOMMO_CONTENT))) {}

  void Renew(uint32_t seed) {
    tiles_ = std::make_shared<const std::vector<nanommo::Terrain>>(
        nanommo::JoinedTerrainsOf(content_->world, seed));
    ground_.emplace(std::span<const nanommo::Terrain>(*tiles_));
  }

  // A place in `land` from which a player picks the node with bare hands.
  std::optional<nanommo::Position> StandBy(const ResourceNode& node,
                                           int land) const {
    const nanommo::Position to{.x = node.at.x, .z = node.at.z};
    for (const float south : {-2.0f, -1.0f, 1.0f, 2.0f}) {
      const nanommo::Position at{.x = node.at.x, .z = node.at.z + south};
      const nanommo::Terrain& tile = ground_->At(at);
      if (node.resource->tool().empty() && tile.shape().join.land == land &&
          tile.Placed(at) && ground_->At(to).Placed(to) &&
          ground_->Meets(at, to)) {
        return at;
      }
    }
    return std::nullopt;
  }

  // Whether a player in one land picked something that grows in another.
  bool Picks(int from, const nanommo::Terrain& tile) {
    const int land = tile.shape().join.land;
    const nanommo::ResourceNodes nodes(tile, land, content_->resources);
    for (int i = 0; i < nanommo::BiomeOf(land).plants_size(); ++i) {
      for (const ResourceNode& node : nodes.Of(i)) {
        if (const auto at = StandBy(node, from)) {
          return Pick(node, *at, from);
        }
      }
    }
    return false;
  }

  bool Pick(const ResourceNode& node, nanommo::Position at, int from) const {
    World world(1, tiles_, content_);
    nanommo::Player alice{.name = "alice", .x = at.x, .z = at.z};
    alice.professions[nanommo::recipes::HERBALISM] = 100000;
    world.Join(1, std::move(alice));
    EXPECT_EQ(world.players().at(1).land, from);
    EXPECT_EQ(world.professions().Harvest(1, node.id).message(), "");
    for (int i = 0; i < 80; ++i) {
      world.Step(kTick);
    }
    return world.professions().harvested().Has(node.id);
  }

  std::shared_ptr<const Content> content_;
  nanommo::Tiles tiles_;
  std::optional<nanommo::WorldGround> ground_;
};

TEST_F(JoinedHarvests, ReachTheNodesOfAllTiles) {
  Renew(1);
  for (const nanommo::Terrain& tile : *tiles_) {
    EXPECT_TRUE(Picks(tile.shape().join.land, tile));
  }
}

TEST_F(JoinedHarvests, ReachOverASeam) {
  bool picked = false;
  for (uint32_t seed = 1; seed <= 20 && !picked; ++seed) {
    Renew(seed);
    for (std::size_t i = 0; i + 1 < tiles_->size() && !picked; ++i) {
      const nanommo::Terrain& north = tiles_->at(i);
      const nanommo::Terrain& south = tiles_->at(i + 1);
      picked = Picks(north.shape().join.land, south) ||
               Picks(south.shape().join.land, north);
    }
  }
  EXPECT_TRUE(picked);
}

}  // namespace
