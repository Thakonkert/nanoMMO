#include "client/ui/hotbar.h"

#include <cstdint>
#include <map>
#include <vector>

#include "gtest/gtest.h"

#include "client/figures/animator.h"
#include "common/content/content.h"
#include "common/content/made.h"
#include "common/content/skills.h"

TEST(Hotbar, TakesEmotesAsSkillsEachPlayerKnows) {
  const nanommo::SkillTable skills;
  std::map<uint32_t, nanommo::skills::Emote> emotes;
  emotes[3].set_id(3);
  emotes[3].set_name("wave");
  emotes[3].set_icon(0xf256);
  nanommo::Hotbar hotbar(skills, emotes);
  const uint32_t wave = nanommo::EmoteSkill(3);
  EXPECT_EQ(nanommo::EmoteOf(wave), 3u);
  EXPECT_EQ(nanommo::EmoteOf(7), 0u);
  EXPECT_GE(wave, nanommo::kDesigned);
  const nanommo::skills::Skill* found = hotbar.Find(wave);
  ASSERT_NE(found, nullptr);
  EXPECT_EQ(found->name(), "/wave");
  EXPECT_EQ(found->look().icon(), 0xf256u);
  ASSERT_EQ(hotbar.emotes().size(), 1u);

  hotbar.Place(wave, 0);
  nanommo::Figure you;
  you.you = true;
  you.level = 1;
  const nanommo::protocol::World world;
  const std::vector<nanommo::HotbarSlot> slots = hotbar.Slots({you}, world, 0);
  ASSERT_FALSE(slots.empty());
  EXPECT_EQ(slots.front().skill, found);
  EXPECT_FALSE(slots.front().no_target);
  EXPECT_EQ(hotbar.Order(), std::vector<uint32_t>{wave});
  nanommo::Hotbar again(skills, emotes);
  again.Arrange(hotbar.Order());
  EXPECT_EQ(again.Order(), std::vector<uint32_t>{wave});
}

TEST(Hotbar, FindsAMadeSkillByItsRecipeAndCallsItByItsName) {
  const nanommo::SkillTable skills =
      nanommo::ReadContent(NANOMMO_CONTENT)->skills;
  const uint32_t id = nanommo::MadeId({.beats = {1, 4, 6}});
  nanommo::Hotbar hotbar(skills);
  ASSERT_NE(hotbar.Find(id), nullptr);
  EXPECT_EQ(hotbar.Find(id)->name(), "Slash Slam");

  nanommo::protocol::World world;
  world.add_skills(1);
  hotbar.Know(world);
  world.add_skills(id);
  EXPECT_TRUE(hotbar.Know(world).empty());
  (*world.mutable_designs())[id] = "Whirl";
  EXPECT_EQ(hotbar.Know(world), std::vector<uint32_t>{id});
  EXPECT_TRUE(hotbar.Know(world).empty());
  EXPECT_EQ(hotbar.Find(id)->name(), "Whirl");
  EXPECT_EQ(hotbar.Learnt(world).back()->id(), id);
  EXPECT_FALSE(hotbar.KeyOf(id).has_value());
  hotbar.Add(id);
  EXPECT_TRUE(hotbar.KeyOf(id).has_value());
}

TEST(Hotbar, PutsASkillInTheSlotOfTheOneItReplaces) {
  nanommo::SkillTable skills;
  skills.by_id[13].set_id(13);
  skills.by_id[7].set_id(7);
  skills.replaced[4] = 13;
  nanommo::Hotbar hotbar(skills);

  hotbar.Arrange({7, 4});
  EXPECT_EQ(hotbar.Order(), (std::vector<uint32_t>{7, 13}));

  hotbar.Arrange({4, 7, 13});
  EXPECT_EQ(hotbar.Order(), (std::vector<uint32_t>{0, 7, 13}));
}

TEST(Hotbar, ShowsTheSwingWithoutATargetUntilAMonsterIsPicked) {
  nanommo::SkillTable skills;
  skills.attack = 5;
  skills.by_id[5].set_id(5);
  skills.by_id[5].mutable_effect()->set_weapon(true);
  const std::map<uint32_t, nanommo::skills::Emote> emotes;
  const nanommo::Hotbar hotbar(skills, emotes);
  nanommo::Figure you;
  you.you = true;
  you.level = 1;
  nanommo::Figure skeleton;
  skeleton.monster = true;
  skeleton.id = 9;
  const nanommo::protocol::World world;

  const std::vector<nanommo::HotbarSlot> alone =
      hotbar.Slots({you, skeleton}, world, 0);
  ASSERT_FALSE(alone.empty());
  EXPECT_TRUE(alone.front().swing);
  EXPECT_TRUE(alone.front().no_target);
  const std::vector<nanommo::HotbarSlot> picked =
      hotbar.Slots({you, skeleton}, world, 9);
  ASSERT_FALSE(picked.empty());
  EXPECT_FALSE(picked.front().no_target);
}

TEST(Hotbar, MarksTheSkillsThatDontFitTheWeaponsHeld) {
  nanommo::SkillTable skills;
  skills.by_id[6].set_id(6);
  skills.by_id[6].set_grip(nanommo::skills::Skill::TWO_HANDED);
  nanommo::Hotbar hotbar(skills);
  hotbar.Arrange({6});
  nanommo::Figure you;
  you.you = true;
  you.level = 1;
  nanommo::protocol::World world;
  world.add_skills(6);

  hotbar.Hold(nanommo::skills::Skill::PAIR);
  EXPECT_TRUE(hotbar.Slots({you}, world, 0).front().wrong_grip);
  hotbar.Hold(nanommo::skills::Skill::TWO_HANDED);
  EXPECT_FALSE(hotbar.Slots({you}, world, 0).front().wrong_grip);
}
