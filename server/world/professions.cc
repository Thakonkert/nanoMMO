#include "server/world/professions.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "common/protocol/drops.h"
#include "common/protocol/messages.h"
#include "common/terrain/place.h"
#include "server/world/levels.h"
#include "server/world/world_helpers.h"

namespace nanommo {

namespace {

int LevelIn(const Player& player, recipes::Profession profession) {
  const auto found = player.professions.find(profession);
  const uint32_t experience =
      found != player.professions.end() ? found->second : 0;
  return LevelFor(experience).number;
}

std::vector<world::Catch> Catchable(const Player& player) {
  std::vector<world::Catch> catchable;
  const int level = LevelIn(player, recipes::FISHING);
  for (const world::Catch& each : BiomeOf(player.land).catches()) {
    if (each.weight() > 0 && static_cast<int>(each.level()) <= level) {
      catchable.push_back(each);
    }
  }
  return catchable;
}

Part Of(recipes::Profession profession) {
  switch (profession) {
    case recipes::WEAPONSMITHING:
      return Of(Msg("Weaponsmithing"));
    case recipes::ALCHEMY:
      return Of(Msg("Alchemy"));
    case recipes::FISHING:
      return Of(Msg("Fishing"));
    case recipes::MINING:
      return Of(Msg("Mining"));
    case recipes::HERBALISM:
      return Of(Msg("Herbalism"));
    default:
      return Of(Msg("Armorsmithing"));
  }
}

}  // namespace

absl::Status Professions::Craft(uint32_t id, uint32_t recipe) {
  const auto player = scene_.players().find(id);
  const auto found = scene_.content().recipes.find(recipe);
  if (player == scene_.players().end() ||
      found == scene_.content().recipes.end()) {
    return Refusal(absl::StatusCode::kNotFound, Msg("There's no such recipe."));
  }
  const recipes::Recipe& making = found->second;
  if (player->second.motion == Motion::kDead) {
    return Dead();
  }
  if (absl::Status stands = Stands(scene_.ground(), player->second);
      !stands.ok()) {
    return stands;
  }
  if (player->second.crafting != 0) {
    return Refusal(absl::StatusCode::kAlreadyExists,
                   Msg("You're making something already."));
  }
  if (LevelIn(player->second, making.profession()) <
      static_cast<int>(making.level())) {
    // Translators: $2 is a profession, as "Alchemy".
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You can make $0 from level $1 in $2.",
                       Of(scene_.content().items, making.output().item(),
                          making.output().count()),
                       making.level(), Of(making.profession())));
  }
  if (const absl::StatusOr<Inventory> bag = Made(id, player->second, making);
      !bag.ok()) {
    return bag.status();
  }
  player->second.crafting = recipe;
  player->second.crafted = std::chrono::nanoseconds::zero();
  return absl::OkStatus();
}

void Professions::StopCrafting(uint32_t id) {
  const auto found = scene_.players().find(id);
  if (found != scene_.players().end()) {
    scene_.Interrupt(id, found->second);
  }
}

absl::Status Professions::Cast(uint32_t id, Position at) {
  const auto found = scene_.players().find(id);
  if (found == scene_.players().end()) {
    return Refusal(absl::StatusCode::kNotFound, Msg("There's nobody to fish."));
  }
  Player& player = found->second;
  if (player.motion == Motion::kDead) {
    return Dead();
  }
  if (player.motion == Motion::kSkill) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You can't cast while you're using a skill."));
  }
  if (absl::Status stands = Stands(scene_.ground(), player); !stands.ok()) {
    return stands;
  }
  if (player.fishing) {
    return Refusal(absl::StatusCode::kAlreadyExists,
                   Msg("You're fishing already."));
  }
  const float reach =
      RodReach(scene_.content().items, player.inventory.items());
  if (reach <= 0.0f) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You need a fishing rod to fish."));
  }
  if (Distance(player, at) > reach) {
    return Refusal(absl::StatusCode::kOutOfRange,
                   Msg("That's too far to cast."));
  }
  if (scene_.ground().At(at).Height(at.x.metres(), at.z.metres()) >=
      Terrain::kSeaLevel) {
    return Refusal(absl::StatusCode::kInvalidArgument,
                   Msg("There's no water there."));
  }
  if (Catchable(player).empty()) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("No fish bite here."));
  }
  scene_.Interrupt(id, player);
  player.way.clear();
  player.yaw = std::atan2(at.x - player.x, at.z - player.z);
  player.fishing = at;
  player.fished = std::chrono::nanoseconds::zero();
  const int level = LevelIn(player, recipes::FISHING);
  const std::chrono::milliseconds latest =
      std::max(kLatestBite * 10 / (9 + level), kSoonestBite);
  player.bite = std::chrono::milliseconds(std::uniform_int_distribution(
      kSoonestBite.count(), latest.count())(scene_.rng()));
  scene_.Pose(player, scene_.content().skills.fishing.cast());
  scene_.Tell(id, Msg("You cast your line."));
  return absl::OkStatus();
}

absl::Status Professions::Reel(uint32_t id) {
  const auto found = scene_.players().find(id);
  if (found == scene_.players().end() || !found->second.fishing) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You're not fishing."));
  }
  Player& player = found->second;
  player.fishing.reset();
  scene_.Pose(player, scene_.content().skills.fishing.reel());
  if (player.fished < player.bite) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You reeled in before a fish bit."));
  }
  const std::vector<world::Catch> catchable = Catchable(player);
  if (catchable.empty()) {
    return absl::OkStatus();
  }
  std::vector<uint32_t> weights;
  weights.reserve(catchable.size());
  for (const world::Catch& each : catchable) {
    weights.push_back(each.weight());
  }
  const world::Catch& caught =
      catchable[std::discrete_distribution<std::size_t>(
          weights.begin(), weights.end())(scene_.rng())];
  const auto item = scene_.content().items.by_id.find(caught.item());
  if (item == scene_.content().items.by_id.end()) {
    return absl::OkStatus();
  }
  if (scene_.Give(player.inventory, caught.item(), 1) == 0) {
    return Refusal(
        absl::StatusCode::kResourceExhausted,
        Msg("Your bag is full, so you let the $0 go.", Of(item->second)));
  }
  Event& landed = scene_.Record(Event::Kind::kCatch, id, player);
  landed.item = caught.item();
  landed.count = 1;
  scene_.Tell(id, Msg("You caught $0.", Of(item->second, 1)));
  Train(id, player, recipes::FISHING, caught.experience());
  return absl::OkStatus();
}

absl::Status Professions::Harvest(uint32_t id, uint32_t node) {
  const auto found = scene_.players().find(id);
  if (found == scene_.players().end()) {
    return Refusal(absl::StatusCode::kNotFound, Msg("There's nothing there."));
  }
  Player& player = found->second;
  if (player.motion == Motion::kDead) {
    return Dead();
  }
  if (player.harvest.node == node) {
    return absl::OkStatus();
  }
  if (player.motion == Motion::kSkill) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You can't, while you're using a skill."));
  }
  if (absl::Status stands = Stands(scene_.ground(), player); !stands.ok()) {
    return stands;
  }
  const std::optional<ResourceNode> grown = NodeOf(player.land, node);
  if (!grown) {
    return Refusal(absl::StatusCode::kNotFound, Msg("There's nothing there."));
  }
  const Position at = PositionOf(Place{.x = grown->at.x, .z = grown->at.z});
  if (!scene_.Reaches(At(player), at, kGatherReach)) {
    return Refusal(absl::StatusCode::kOutOfRange,
                   Msg("You're too far away to harvest that."));
  }
  if (harvested_.Has(node)) {
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("That hasn't grown back yet."));
  }
  const resources::Resource& resource = *grown->resource;
  const int level = LevelIn(player, resource.profession());
  if (level < static_cast<int>(resource.level())) {
    // Translators: $0 is what grows there, as "Obsidian Cluster", and $2 a
    // profession, as "Mining".
    return Refusal(absl::StatusCode::kFailedPrecondition,
                   Msg("You can harvest $0 from level $1 in $2.", Of(resource),
                       resource.level(), Of(resource.profession())));
  }
  const ItemTable& items = scene_.content().items;
  const items::Item* tool = nullptr;
  if (!resource.tool().empty()) {
    tool = ToolIn(items, player.inventory.items(), resource.tool());
    if (tool == nullptr) {
      const items::Item* first = FirstToolOf(items, resource.tool());
      // Translators: $0 is a tool, as "a Pickaxe".
      return Refusal(absl::StatusCode::kFailedPrecondition,
                     Msg("You need $0 to harvest that.", Of(*first, 1)));
    }
  }
  Inventory bag = player.inventory;
  const resources::Produce& first = resource.yields(0);
  if (scene_.Give(bag, first.item(), 1) == 0) {
    return Refusal(absl::StatusCode::kResourceExhausted,
                   Msg("Your bag is full. Make room for $0 first.",
                       Of(items, first.item(), 1)));
  }
  scene_.Interrupt(id, player);
  player.way.clear();
  player.yaw = std::atan2(at.x - player.x, at.z - player.z);
  scene_.Pose(player, resource.pose());
  const float swing = 0.001f * static_cast<float>(player.effect.cast_ms());
  const float speed = 0.1f * static_cast<float>(9 + level) *
                      (tool != nullptr ? SpeedOf(*tool) : 1.0f);
  // Rounded up, but for the error of a float.
  const int swings = std::max(
      static_cast<int>(std::ceil(resource.seconds() / speed / swing - 0.01f)),
      1);
  player.harvest = {.node = node,
                    .tool = tool != nullptr ? tool->id() : 0,
                    .swings = swings,
                    .takes = swings};
  return absl::OkStatus();
}

void Professions::Step(uint32_t id, Player& player,
                       std::chrono::nanoseconds time) {
  Make(id, player, time);
  Fish(id, player, time);
  Swing(id, player);
}

void Professions::Make(uint32_t id, Player& player,
                       std::chrono::nanoseconds time) {
  const auto found = scene_.content().recipes.find(player.crafting);
  if (found == scene_.content().recipes.end()) {
    return;
  }
  player.crafted += time;
  const recipes::Recipe& recipe = found->second;
  if (player.crafted < std::chrono::seconds(recipe.seconds())) {
    return;
  }
  player.crafting = 0;
  const Part made = Of(scene_.content().items, recipe.output().item(),
                       recipe.output().count());
  // Check again, since the bag may have changed since the craft started.
  absl::StatusOr<Inventory> bag = Made(id, player, recipe);
  if (!bag.ok()) {
    // Translators: $1 is why, a whole sentence.
    scene_.Refuse(
        id, Msg("You couldn't make $0. $1", made, SentenceOf(bag.status())));
    return;
  }
  player.inventory = *std::move(bag);
  Event& crafted = scene_.Record(Event::Kind::kCraft, id, player);
  crafted.item = recipe.output().item();
  crafted.count = recipe.output().count();
  scene_.Tell(id, Msg("You made $0.", made));
  Train(id, player, recipe.profession(), recipe.experience());
}

void Professions::Fish(uint32_t id, Player& player,
                       std::chrono::nanoseconds time) {
  if (!player.fishing) {
    return;
  }
  const bool waiting = player.fished < player.bite;
  player.fished += time;
  if (waiting && player.fished >= player.bite) {
    scene_.Pose(player, scene_.content().skills.fishing.bite());
    scene_.Tell(id, Msg("A fish bites! Reel it in."));
  } else if (player.fished >= player.bite + kReelTime) {
    player.fishing.reset();
    scene_.Tell(id, Msg("The fish got away."));
  }
}

void Professions::Swing(uint32_t id, Player& player) {
  if (player.harvest.node == 0) {
    return;
  }
  const std::optional<ResourceNode> node =
      NodeOf(player.land, player.harvest.node);
  if (!node || harvested_.Has(player.harvest.node)) {
    player.harvest = {};
    scene_.Refuse(id, Msg("Somebody else harvested that first."));
    return;
  }
  if (--player.harvest.swings > 0) {
    scene_.Pose(player, node->resource->pose());
    return;
  }
  player.harvest = {};
  Reap(id, player, *node);
}

void Professions::Reap(uint32_t id, Player& player, const ResourceNode& node) {
  const resources::Resource& resource = *node.resource;
  std::vector<Part> got;
  std::vector<Part> left;
  for (const resources::Produce& yield : resource.yields()) {
    if (yield.chance() > 0.0f && std::uniform_real_distribution<float>()(
                                     scene_.rng()) >= yield.chance()) {
      continue;
    }
    const uint32_t least = std::max(yield.least(), 1u);
    const uint32_t count = std::uniform_int_distribution(
        least, std::max(yield.most(), least))(scene_.rng());
    const uint32_t fitted = scene_.Give(player.inventory, yield.item(), count);
    if (fitted > 0) {
      got.push_back(Of(scene_.content().items, yield.item(), fitted));
      Event& harvested = scene_.Record(Event::Kind::kHarvest, id, player);
      harvested.item = yield.item();
      harvested.count = fitted;
    }
    if (fitted < count) {
      left.push_back(Of(scene_.content().items, yield.item(), count - fitted));
    }
  }
  if (!left.empty()) {
    scene_.Refuse(id,
                  Msg("Your bag is full, so you left $0 behind.", List(left)));
  }
  // It stays for somebody with room in their bag.
  if (got.empty() && !left.empty()) {
    return;
  }
  if (!got.empty()) {
    scene_.Tell(id, Msg("You harvested $0.", List(std::move(got))));
  }
  harvested_.Take(node.id, scene_.clock() + std::chrono::seconds(
                                                resource.regrows_seconds()));
  Train(id, player, resource.profession(), resource.experience());
}

std::optional<ResourceNode> Professions::NodeOf(int land, uint32_t node) {
  const WorldGround& ground = scene_.ground();
  for (const Terrain& tile : ground.tiles()) {
    if (ground.joined()) {
      land = tile.shape().join.land;
    }
    const auto [nodes, made] =
        nodes_.try_emplace(land, tile, land, scene_.content().resources);
    if (const std::optional<ResourceNode> found = nodes->second.Find(node)) {
      return found;
    }
  }
  return std::nullopt;
}

absl::StatusOr<Inventory> Professions::Made(uint32_t id, const Player& player,
                                            const recipes::Recipe& recipe) {
  const recipes::ItemCount& output = recipe.output();
  Inventory bag = player.inventory;
  for (const recipes::ItemCount& input : recipe.inputs()) {
    uint32_t left = input.count();
    for (uint32_t slot = 0; slot < kBagSlots && left > 0; ++slot) {
      const items::Stack* stack = bag.At(InBag(slot));
      if (stack == nullptr || stack->item() != input.item() ||
          trading_.Holds(id, InBag(slot))) {
        continue;
      }
      const uint32_t taken = std::min(left, CountOf(*stack));
      if (absl::Status took = bag.Take(InBag(slot), taken); !took.ok()) {
        return took;
      }
      left -= taken;
    }
    if (left > 0) {
      // Translators: $0 is so many of an item, as "10 Bones", and $1 what's
      // made, as "a Bone Sword".
      return Refusal(
          absl::StatusCode::kFailedPrecondition,
          Msg("You need $0 in your bag to make $1.",
              Of(scene_.content().items, input.item(), input.count()),
              Of(scene_.content().items, output.item(), output.count())));
    }
  }
  if (scene_.Give(bag, output.item(), output.count()) < output.count()) {
    return Refusal(
        absl::StatusCode::kResourceExhausted,
        Msg("Your bag is full. Make room for $0 first.",
            Of(scene_.content().items, output.item(), output.count())));
  }
  return bag;
}

void Professions::Train(uint32_t id, Player& player,
                        recipes::Profession profession, uint32_t experience) {
  const int level = LevelIn(player, profession);
  player.professions[profession] += experience;
  ++player.quests_revision;
  if (const int now = LevelIn(player, profession); now > level) {
    // Translators: $1 is a profession, as "Alchemy".
    scene_.Tell(id, Msg("You're level $0 in $1 now.", now, Of(profession)));
  }
}

}  // namespace nanommo
