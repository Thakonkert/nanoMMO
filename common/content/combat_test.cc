#include "common/content/combat.h"

#include <string>

#include "absl/status/status.h"
#include "gtest/gtest.h"

namespace {

nanommo::combat::Critical Rules() {
  nanommo::combat::Critical rules;
  rules.set_chance(5);
  rules.set_most(30);
  rules.set_damage(1.5f);
  return rules;
}

}  // namespace

TEST(Combat, ReadsTheCriticalHits) {
  const absl::StatusOr<nanommo::combat::Combat> rules =
      nanommo::ParseCombat("critical { chance: 5 most: 30 damage: 1.5 }");
  ASSERT_TRUE(rules.ok()) << rules.status();
  EXPECT_EQ(rules->critical().chance(), 5u);
  EXPECT_EQ(rules->critical().most(), 30u);
  EXPECT_FLOAT_EQ(rules->critical().damage(), 1.5f);
}

TEST(Combat, RefusesChancesOutOfOrderAndWeakCriticalHits) {
  for (const std::string wrong :
       {"critical { chance: 40 most: 30 damage: 1.5 }",
        "critical { chance: 5 most: 101 damage: 1.5 }",
        "critical { chance: 5 most: 30 damage: 0.5 }",
        "critical { chance: 5 most: 30 }", ""}) {
    EXPECT_TRUE(absl::IsInvalidArgument(nanommo::ParseCombat(wrong).status()))
        << wrong;
  }
}

TEST(Combat, AddsItemsToTheChanceUpToTheHighest) {
  EXPECT_FLOAT_EQ(nanommo::CriticalChance(Rules(), 0), 0.05f);
  EXPECT_FLOAT_EQ(nanommo::CriticalChance(Rules(), 10), 0.15f);
  EXPECT_FLOAT_EQ(nanommo::CriticalChance(Rules(), 25), 0.3f);
  EXPECT_FLOAT_EQ(nanommo::CriticalChance(Rules(), 1000), 0.3f);
  EXPECT_FLOAT_EQ(nanommo::CriticalChance(Rules(), -10), 0.0f);
  EXPECT_FLOAT_EQ(nanommo::CriticalChance({}, 1000), 0.0f);
}

TEST(Combat, RoundsTheDamageOfACriticalHit) {
  EXPECT_EQ(nanommo::CriticalDamage(Rules(), 15), 23);
  EXPECT_EQ(nanommo::CriticalDamage(Rules(), 20), 30);
  EXPECT_EQ(nanommo::CriticalDamage(Rules(), 0), 0);
}
