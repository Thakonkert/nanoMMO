#include <algorithm>
#include <cstdint>
#include <memory>
#include <numbers>
#include <string_view>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/items.h"
#include "common/protocol/messages.h"
#include "common/protocol/places.h"
#include "common/terrain/terrain.h"
#include "server/world/world.h"

namespace nanommo {
namespace {

uint32_t Petting(const Content& content) {
  for (const auto& [id, emote] : content.emotes) {
    if (emote.needs_pet()) {
      return id;
    }
  }
  return 0;
}

void Wear(World& world, std::string_view item, items::Slot slot) {
  ASSERT_TRUE(world.GiveItem(1, item, 1).ok());
  uint32_t from = 0;
  while (!world.bags().Move(1, InBag(from), Worn(slot), 0).ok()) {
    ASSERT_LT(++from, kBagSlots);
  }
}

class PettingTest : public testing::Test {
 protected:
  PettingTest() { world_.Join(1, {.name = "alice"}); }

  const std::shared_ptr<const Content> content_ =
      std::make_shared<const Content>(*ReadContent(NANOMMO_CONTENT));
  World world_{1, Terrain(), content_};
  const uint32_t petting_ = Petting(*content_);
};

TEST_F(PettingTest, NeedsAPet) {
  EXPECT_EQ(world_.Emote(1, petting_).status().message(),
            "You need a pet in your pet slot for that.");
  EXPECT_EQ(world_.players().at(1).emote, 0u);

  Wear(world_, "Kitten", items::SLOT_PET);
  const auto said = world_.Emote(1, petting_);
  ASSERT_TRUE(said.ok()) << said.status();
  EXPECT_EQ(said->english, "alice pets their Kitten.");
  EXPECT_EQ(world_.players().at(1).emote, petting_);
}

TEST_F(PettingTest, GoesToAnAnimalOfTheTownInReach) {
  const Player& alice = world_.players().at(1);
  Npc cat{.name = "Marmalade", .kind = 13, .x = alice.x + 2.0f, .z = alice.z};
  world_.Spawn(cat);
  EXPECT_FALSE(world_.Emote(1, petting_).ok());

  cat.x = alice.x + 0.8f;
  const uint32_t beside = world_.Spawn(cat);
  world_.Spawn({.name = "Guard", .kind = 1, .x = alice.x, .z = alice.z});
  const auto said = world_.Emote(1, petting_);
  ASSERT_TRUE(said.ok()) << said.status();
  EXPECT_EQ(said->english, "alice pets Marmalade.");
  EXPECT_EQ(alice.emote, petting_);
  EXPECT_NEAR(alice.yaw, 0.5f * std::numbers::pi_v<float>, 0.01f);
  EXPECT_EQ(world_.townsfolk().all().at(beside).with, 1u);

  Wear(world_, "Kitten", items::SLOT_PET);
  EXPECT_EQ(world_.Emote(1, petting_)->english, "alice pets Marmalade.");
}

TEST_F(PettingTest, IsntForClockwork) {
  const Player& alice = world_.players().at(1);
  const auto carrier = std::ranges::find_if(
      content_->npcs.kinds,
      [](const auto& kind) { return kind.second.name() == "Bread Carrier"; });
  ASSERT_NE(carrier, content_->npcs.kinds.end());
  world_.Spawn({.name = "Bread Carrier",
                .kind = carrier->first,
                .x = alice.x + 0.8f,
                .z = alice.z});
  EXPECT_FALSE(world_.Emote(1, petting_).ok());
}

TEST_F(PettingTest, IsRefusedOnAMount) {
  Wear(world_, "Kitten", items::SLOT_PET);
  Wear(world_, "Chestnut Horse", items::SLOT_MOUNT);
  ASSERT_TRUE(world_.Ride(1).ok());
  EXPECT_EQ(world_.Emote(1, petting_).status().message(),
            "You can't, while you're riding.");
}

}  // namespace
}  // namespace nanommo
