#include "common/content/grip.h"

#include <cstdint>
#include <map>

#include "gtest/gtest.h"

#include "common/content/items.h"

namespace nanommo {
namespace {

constexpr uint32_t kSword = 1;
constexpr uint32_t kGreatsword = 2;
constexpr uint32_t kShield = 3;

ItemTable Arms() {
  ItemTable arms;
  arms.by_id[kSword].mutable_weapon()->set_damage(10);
  arms.by_id[kGreatsword].mutable_weapon()->set_damage(30);
  arms.by_id[kGreatsword].mutable_equip()->set_two_handed(true);
  arms.by_id[kShield].mutable_equip()->set_slot(items::SLOT_OFF_HAND);
  return arms;
}

skills::Skill::Grip With(const std::map<items::Slot, uint32_t>& held) {
  WornItems worn;
  for (const auto& [slot, item] : held) {
    worn[slot].set_item(item);
  }
  return GripOf(Arms(), worn);
}

TEST(Grip, GoesByTheWeaponsInTheTwoHands) {
  constexpr items::Slot kMain = items::SLOT_MAIN_HAND;
  constexpr items::Slot kOff = items::SLOT_OFF_HAND;
  EXPECT_EQ(With({{kMain, kGreatsword}}), skills::Skill::TWO_HANDED);
  EXPECT_EQ(With({{kMain, kSword}, {kOff, kSword}}), skills::Skill::PAIR);
  EXPECT_EQ(With({{kMain, kSword}, {kOff, kShield}}), skills::Skill::ANY);
  EXPECT_EQ(With({{kMain, kSword}}), skills::Skill::ANY);
  EXPECT_EQ(With({{kOff, kSword}}), skills::Skill::ANY);
  EXPECT_EQ(With({}), skills::Skill::ANY);
}

TEST(Grip, FitsASkillThatAsksForItOrForNone) {
  skills::Skill skill;
  EXPECT_TRUE(FitsGrip(skill, skills::Skill::ANY));
  EXPECT_TRUE(FitsGrip(skill, skills::Skill::PAIR));

  skill.set_grip(skills::Skill::TWO_HANDED);
  EXPECT_TRUE(FitsGrip(skill, skills::Skill::TWO_HANDED));
  EXPECT_FALSE(FitsGrip(skill, skills::Skill::PAIR));
  EXPECT_FALSE(FitsGrip(skill, skills::Skill::ANY));
}

}  // namespace
}  // namespace nanommo
