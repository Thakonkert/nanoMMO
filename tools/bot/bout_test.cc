#include "tools/bot/bout.h"

#include <cmath>
#include <cstdint>
#include <map>
#include <random>
#include <set>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"

namespace nanommo {
namespace {

constexpr uint32_t kThrust = 1;
constexpr uint32_t kSecondWind = 3;
constexpr uint32_t kStrike = 5;
constexpr uint32_t kFrostNova = 7;
const Bout kClose{.foe = {.x = 1.0f}, .health = 100, .max_health = 100};

class ChooseSkillTest : public testing::Test {
 protected:
  std::set<uint32_t> Choices(const Bout& bout,
                             const std::map<uint32_t, uint32_t>& cooldowns) {
    const std::vector<uint32_t> known = {kThrust, kSecondWind, kStrike,
                                         kFrostNova};
    std::set<uint32_t> choices;
    for (int i = 0; i < 100; ++i) {
      choices.insert(ChooseSkill(content_, known, cooldowns, bout, random_));
    }
    return choices;
  }

  const Content content_ = *ReadContent(NANOMMO_CONTENT);
  std::mt19937 random_{1};
};

TEST_F(ChooseSkillTest, LeavesTheSwingToTheAttackKey) {
  EXPECT_EQ(Choices(kClose, {}), (std::set<uint32_t>{kThrust, kFrostNova}));
}

TEST_F(ChooseSkillTest, HealsOnceItIsHurt) {
  const Bout hurt{.foe = {.x = 1.0f}, .health = 50, .max_health = 100};
  EXPECT_TRUE(Choices(hurt, {}).contains(kSecondWind));
}

TEST_F(ChooseSkillTest, HitsAllAroundWithTheTargetInReachAlone) {
  const Bout far{.foe = {.x = 12.0f}, .health = 100, .max_health = 100};
  EXPECT_EQ(Choices(far, {}), std::set<uint32_t>{kThrust});
}

TEST_F(ChooseSkillTest, WaitsForACooldown) {
  EXPECT_EQ(Choices(kClose, {{kThrust, 900}}), std::set<uint32_t>{kFrostNova});
  EXPECT_EQ(Choices(kClose, {{kThrust, 900}, {kFrostNova, 4000}}),
            std::set<uint32_t>{0});
}

TEST_F(ChooseSkillTest, LeavesOutWhatItsWeaponsDontFit) {
  constexpr uint32_t kEarthsplitter = 6;
  const std::vector<uint32_t> known = {kEarthsplitter};
  Bout bout = kClose;
  EXPECT_EQ(ChooseSkill(content_, known, {}, bout, random_), 0);
  bout.grip = skills::Skill::TWO_HANDED;
  EXPECT_EQ(ChooseSkill(content_, known, {}, bout, random_), kEarthsplitter);
}

TEST(StepAround, StaysAtArmsLengthOnAWholeRound) {
  constexpr float kStep = 0.26f;
  for (const float turn : {-1.0f, 1.0f}) {
    Bout bout{.here = {.x = 3.4f}, .girth = 0.4f};
    float turned = 0.0f;
    for (int i = 0; i < 60; ++i) {
      const protocol::Input keys = StepAround(bout, turn);
      EXPECT_NEAR(std::hypot(keys.x(), keys.z()), 1.0f, 0.001f);
      EXPECT_TRUE(keys.run());
      EXPECT_FALSE(keys.attack());
      const Place here = bout.here;
      const Place next{.x = here.x + kStep * keys.x(),
                       .z = here.z + kStep * keys.z()};
      turned +=
          std::asin((here.x * next.z - here.z * next.x) /
                    (std::hypot(here.x, here.z) * std::hypot(next.x, next.z)));
      bout.here = next;
    }
    EXPECT_NEAR(bout.Away(), kArmsLength, 0.15f);
    EXPECT_GT(std::abs(turned), 6.0f);
  }
}

}  // namespace
}  // namespace nanommo
