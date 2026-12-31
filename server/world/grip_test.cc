#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/protocol/places.h"
#include "common/terrain/terrain.h"
#include "server/testing/test_content.h"
#include "server/world/world.h"

namespace nanommo {
namespace {

constexpr uint32_t kGreatsword = 1;
constexpr uint32_t kSword = 2;
constexpr uint32_t kSlam = 1;
constexpr uint32_t kFlurry = 2;
constexpr uint32_t kPlayer = 1;

std::shared_ptr<const Content> Arms() {
  return testing::With(
      *ParseItems(R"pb(
        items {
          id: 1
          name: "Greatsword"
          weapon { reach: 2 swing_ms: 2000 hit_ms: 900 damage: 30 }
          equip { slot: SLOT_MAIN_HAND two_handed: true }
          look { length: 2 second_grip: 0.1 }
        }
        items {
          id: 2
          name: "Sword"
          weapon { reach: 2 swing_ms: 2000 hit_ms: 900 damage: 15 }
          equip { slot: SLOT_MAIN_HAND }
        }
      )pb"),
      *ParseSkills(R"pb(
        skills {
          id: 1
          name: "Slam"
          level: 1
          grip: TWO_HANDED
          effect { cast_ms: 500 hit_ms: 200 reach: 3 damage: 5 all: true }
        }
        skills {
          id: 2
          name: "Flurry"
          level: 1
          grip: PAIR
          effect { cast_ms: 500 hit_ms: 200 reach: 3 damage: 5 all: true }
        }
      )pb"));
}

/// A player with these weapons in the main hand and the off hand, in a world.
std::unique_ptr<World> Holding(const std::vector<uint32_t>& weapons) {
  auto world = std::make_unique<World>(1, Terrain(), Arms());
  Player player{.skills = {kSlam, kFlurry}};
  items::Slot slot = items::SLOT_MAIN_HAND;
  for (const uint32_t weapon : weapons) {
    items::Stack stack;
    stack.set_item(weapon);
    player.inventory.Add(Arms()->items, stack);
    EXPECT_TRUE(
        player.inventory.Move(Arms()->items, InBag(0), Worn(slot)).ok());
    slot = items::SLOT_OFF_HAND;
  }
  world->Join(kPlayer, player);
  world->TakeNotices();
  return world;
}

/// What a player with these weapons hears, or "" for a skill that starts.
std::string Cast(const std::vector<uint32_t>& weapons, uint32_t skill) {
  const std::unique_ptr<World> world = Holding(weapons);
  world->UseSkill(kPlayer, skill);
  world->Step(std::chrono::milliseconds(50));
  const std::vector<Notice> notices = world->TakeNotices();
  EXPECT_EQ(world->players().at(kPlayer).motion == Motion::kSkill,
            notices.empty());
  return notices.empty() ? "" : notices.front().text;
}

TEST(Grip, ASkillForBothHandsOnOneWeaponIsRefusedWithOthers) {
  const std::string why = "Slam takes a weapon held in both hands.";
  EXPECT_EQ(Cast({kGreatsword}, kSlam), "");
  EXPECT_EQ(Cast({kSword}, kSlam), why);
  EXPECT_EQ(Cast({kSword, kSword}, kSlam), why);
  EXPECT_EQ(Cast({}, kSlam), why);
}

TEST(Grip, ASkillForAPairIsRefusedWithoutASecondWeapon) {
  const std::string why = "Flurry takes a weapon in each hand.";
  EXPECT_EQ(Cast({kSword, kSword}, kFlurry), "");
  EXPECT_EQ(Cast({kSword}, kFlurry), why);
  EXPECT_EQ(Cast({kGreatsword}, kFlurry), why);
}

TEST(Grip, AWeaponPutAwayWhileASkillWaitsForTheLandingKeepsItFromStarting) {
  const std::unique_ptr<World> world = Holding({kGreatsword});
  world->UseSkill(kPlayer, kSlam);
  ASSERT_TRUE(
      world->bags().Move(kPlayer, Worn(items::SLOT_MAIN_HAND), InBag(5)).ok());

  world->Step(std::chrono::milliseconds(50));

  EXPECT_NE(world->players().at(kPlayer).motion, Motion::kSkill);
}

}  // namespace
}  // namespace nanommo
