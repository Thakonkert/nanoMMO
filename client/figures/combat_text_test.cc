#include "client/figures/combat_text.h"

#include <cstdint>

#include "gtest/gtest.h"

#include "common/protocol/nanommo.pb.h"

namespace {
nanommo::protocol::Event Happened(nanommo::protocol::EventKind kind,
                                  uint32_t player, uint32_t amount,
                                  uint32_t monster = 0) {
  nanommo::protocol::Event event;
  event.set_kind(kind);
  event.set_player(player);
  event.set_amount(amount);
  event.set_monster(monster);
  return event;
}

}  // namespace

TEST(CombatText, ShowsEachEventOverItsUnitUntilItFades) {
  nanommo::CombatText text;
  text.Add(Happened(nanommo::protocol::EVENT_HIT, 1, 15, 7), 1);
  text.Add(Happened(nanommo::protocol::EVENT_HEAL, 2, 40), 1);
  text.Add(Happened(nanommo::protocol::EVENT_LEVEL, 1, 5), 1);
  ASSERT_EQ(text.popups().size(), 3u);
  const nanommo::Popup& hit = text.popups()[0];
  EXPECT_EQ(hit.text, "15");
  EXPECT_EQ(hit.unit, 7u);
  EXPECT_TRUE(hit.monster);
  const nanommo::Popup& heal = text.popups()[1];
  EXPECT_EQ(heal.text, "+40");
  EXPECT_EQ(heal.unit, 2u);
  EXPECT_FALSE(heal.monster);
  EXPECT_LT(heal.scale, hit.scale);
  EXPECT_EQ(text.popups()[2].text, "Level 5");

  text.Add(Happened(static_cast<nanommo::protocol::EventKind>(9), 1, 3), 1);
  EXPECT_EQ(text.popups().size(), 3u);

  text.Update(nanommo::CombatText::kLife / 2);
  EXPECT_EQ(text.popups().size(), 3u);
  text.Update(nanommo::CombatText::kLife / 2);
  EXPECT_TRUE(text.popups().empty());
}

TEST(CombatText, WeighsAHitAgainstYourUsualOnes) {
  nanommo::CombatText text;
  for (int i = 0; i < 6; ++i) {
    text.Add(Happened(nanommo::protocol::EVENT_HIT, 1, 20, 7), 1);
  }
  text.Add(Happened(nanommo::protocol::EVENT_HIT, 2, 400, 7), 1);
  text.Add(Happened(nanommo::protocol::EVENT_HIT, 1, 34, 7), 1);
  text.Add(Happened(nanommo::protocol::EVENT_HIT, 1, 90, 7), 1);
  text.Add(Happened(nanommo::protocol::EVENT_HIT, 1, 8, 7), 1);
  ASSERT_EQ(text.popups().size(), 10u);
  EXPECT_EQ(text.popups()[0].heavy, 0.0f);
  EXPECT_EQ(text.popups()[5].heavy, 0.0f);
  EXPECT_EQ(text.popups()[6].heavy, 0.0f);
  EXPECT_NEAR(text.popups()[7].heavy, 0.55f, 0.01f);
  EXPECT_EQ(text.popups()[8].heavy, 1.0f);
  EXPECT_EQ(text.popups()[9].heavy, 0.0f);
}

TEST(CombatText, LandsLargeSettlesAndThenRises) {
  nanommo::Popup light{.text = "20", .monster = true};
  nanommo::Popup heavy{.text = "90", .monster = true, .heavy = 1.0f};
  EXPECT_NEAR(nanommo::PoseOf(light).scale, 1.25f, 0.001f);
  EXPECT_GT(nanommo::PoseOf(heavy).scale, nanommo::PoseOf(light).scale);
  light.age = 0.18f;
  EXPECT_NEAR(nanommo::PoseOf(light).scale, 1.0f, 0.01f);
  EXPECT_EQ(nanommo::PoseOf(light).rise, 0.0f);
  EXPECT_EQ(nanommo::PoseOf(light).shown, 1.0f);
  light.age = 0.99f * nanommo::CombatText::kLife;
  EXPECT_GT(nanommo::PoseOf(light).rise, 1.1f);
  EXPECT_LT(nanommo::PoseOf(light).shown, 0.1f);
}
