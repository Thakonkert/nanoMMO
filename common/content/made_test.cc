#include "common/content/made.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "absl/status/statusor.h"
#include "absl/strings/ascii.h"
#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/skills.h"

namespace {

using nanommo::Carry;
using nanommo::Composed;
using nanommo::MadeRecipe;

constexpr uint32_t kSlash = 1;
constexpr uint32_t kLaunch = 2;
constexpr uint32_t kStab = 3;
constexpr uint32_t kSpin = 4;
constexpr uint32_t kLeap = 5;
constexpr uint32_t kSlam = 6;
constexpr uint32_t kFire = 4;

nanommo::SkillTable Moves() {
  return *nanommo::ParseSkills(R"pb(
    parts {
      id: 4
      name: "Fire"
      kind: ELEMENT
      level: 1
      color: 0xFF0000FF
      effect { burn: 5 burn_ms: 3000 }
      times { damage: 0.5 }
      look { art { kind: FLAMES at: TARGET from_ms: 20 for_ms: 100 size: 1 } }
    }
    beats {
      id: 1
      name: "Slash"
      level: 1
      cut {
        ms: 400
        left: true
        blows { at_ms: 200 damage: 10 reach: 2 push: 1 }
        strides { at_ms: 200 ahead: 0.5 }
        move {
          keys {
            at_ms: 400
            turns { joint: CHEST yaw: -40 }
          }
        }
        art { kind: SHOCK from_ms: 200 for_ms: 100 size: 1 }
      }
      back {
        ms: 300
        blows { at_ms: 100 damage: 10 reach: 2 }
        move {
          keys {
            at_ms: 300
            turns { joint: CHEST yaw: 40 }
          }
        }
      }
    }
    beats {
      id: 2
      name: "Launch"
      level: 1
      cut {
        ms: 400
        aloft: 1
        blows { at_ms: 300 damage: 10 reach: 2 lift: 2 }
        move { keys { at_ms: 400 lift: 1 } }
      }
    }
    beats {
      id: 3
      name: "Stab"
      level: 3
      cut {
        ms: 400
        blows { at_ms: 200 damage: 10 reach: 3 }
        move { keys { at_ms: 400 lift: -0.1 } }
      }
    }
    beats {
      id: 4
      name: "Spin"
      level: 1
      cut {
        ms: 500
        blows { at_ms: 300 damage: 10 reach: 2 all: true }
        move {
          keys {
            at_ms: 500
            turns { joint: HIPS yaw: -350 }
          }
        }
      }
    }
    beats {
      id: 5
      name: "Leap"
      level: 1
      cut {
        ms: 300
        aloft: 1
        glide: 1.5
        strides { at_ms: 300 ahead: 1.5 }
        move { keys { at_ms: 300 lift: 1 } }
      }
    }
    beats {
      id: 6
      name: "Slam"
      level: 1
      cut {
        ms: 500
        blows { at_ms: 300 damage: 20 reach: 3 all: true lift: -6 }
        move {
          keys { at_ms: 100 lift: 0.4 }
          keys { at_ms: 300 lift: -0.3 }
        }
      }
    }
  )pb");
}

const Composed& Made(const nanommo::SkillTable& skills,
                     std::vector<uint32_t> beats, uint32_t element = 0) {
  return *skills.made->Look(
      nanommo::MadeId({.beats = std::move(beats), .element = element}));
}

float HipsAt(const nanommo::skills::Key& key) {
  for (const auto& turn : key.turns()) {
    if (turn.joint() == nanommo::skills::HIPS) {
      return turn.yaw();
    }
  }
  return 0.0f;
}

TEST(Made, TheIdIsTheRecipe) {
  const uint32_t id =
      nanommo::MadeId({.beats = {kSlash, kSpin, kSlam}, .element = kFire});
  EXPECT_TRUE(nanommo::IsMade(id));
  EXPECT_FALSE(nanommo::IsDesigned(id));
  EXPECT_EQ(nanommo::EmoteOf(id), 0u);
  const std::optional<MadeRecipe> recipe = nanommo::RecipeOf(id);
  ASSERT_TRUE(recipe.has_value());
  EXPECT_EQ(recipe->beats, (std::vector<uint32_t>{kSlash, kSpin, kSlam}));
  EXPECT_EQ(recipe->element, kFire);
}

TEST(Made, RefusesARecipeWithoutBeatsOrWithAGapOrTooMany) {
  EXPECT_EQ(nanommo::MadeId({}), 0u);
  EXPECT_EQ(nanommo::MadeId({.beats = {1, 1, 1, 1, 1, 1}}), 0u);
  EXPECT_EQ(nanommo::MadeId({.beats = {1, 0, 1}}), 0u);
  EXPECT_EQ(nanommo::MadeId({.beats = {32}}), 0u);
  EXPECT_FALSE(nanommo::RecipeOf(nanommo::kMadeSkill).has_value());
  EXPECT_FALSE(
      nanommo::RecipeOf(nanommo::kMadeSkill | 1 | 1 << 10).has_value());
  EXPECT_FALSE(nanommo::RecipeOf(7).has_value());
}

TEST(Made, IsAbsentForABeatOrAnElementThatIsNotInTheContent) {
  const nanommo::SkillTable skills = Moves();
  EXPECT_EQ(nanommo::FindSkill(skills, nanommo::MadeId({.beats = {1, 9}})),
            nullptr);
  EXPECT_EQ(nanommo::FindSkill(
                skills, nanommo::MadeId({.beats = {1, 1}, .element = 7})),
            nullptr);
  EXPECT_NE(nanommo::FindSkill(skills, nanommo::MadeId({.beats = {1, 1}})),
            nullptr);
}

TEST(Made, EachBeatGoesOnFromTheEndOfTheOneBefore) {
  const nanommo::SkillTable skills = Moves();
  const Composed& made = Made(skills, {kStab, kSlash});
  const nanommo::skills::Effect& effect = made.skill.effect();
  ASSERT_EQ(effect.blows_size(), 2);
  EXPECT_EQ(effect.blows(0).at_ms(), 200u);
  EXPECT_EQ(effect.blows(1).at_ms(), 600u);
  EXPECT_EQ(effect.hit_ms(), 200u);
  EXPECT_EQ(effect.strides(0).at_ms(), 600u);
  EXPECT_EQ(made.skill.look().art(0).from_ms(), 600u);
  EXPECT_EQ(made.steps[1].from_ms, 400u);
  EXPECT_GT(effect.cast_ms(), 800u);
  EXPECT_EQ(made.skill.level(), 3u);
}

TEST(Made, ACutThatEndsOnTheLeftComesBackFromThere) {
  const nanommo::SkillTable skills = Moves();
  const Composed& made = Made(skills, {kSlash, kSlash, kSlash});
  const nanommo::skills::Effect& effect = made.skill.effect();
  ASSERT_EQ(effect.blows_size(), 3);
  EXPECT_EQ(effect.blows(1).at_ms(), 400u + 100u);
  EXPECT_EQ(effect.blows(2).at_ms(), 400u + 300u + 200u);
  EXPECT_EQ(made.steps[1].carry, Carry::kNone);
  EXPECT_EQ(made.steps[1].damage, 10u);
}

TEST(Made, TheLastBlowIsTheHardestAndTheSameMoveAgainIsWeaker) {
  const nanommo::SkillTable skills = Moves();
  const Composed& made = Made(skills, {kStab, kStab, kSlash});
  EXPECT_EQ(made.steps[0].damage, 10u);
  EXPECT_EQ(made.steps[1].carry, Carry::kAgain);
  EXPECT_EQ(made.steps[1].damage, 7u);
  EXPECT_EQ(made.steps[2].damage, 13u);
  EXPECT_FLOAT_EQ(made.skill.effect().blows(2).push(), 1.8f);
  EXPECT_EQ(made.skill.effect().damage(), 30u);
}

TEST(Made, KeepsTheTurnsOfASpinThroughTheMovesAfterIt) {
  const nanommo::SkillTable skills = Moves();
  const Composed& made = Made(skills, {kSpin, kStab, kSpin, kStab});
  const auto& keys = made.skill.look().move().keys();
  ASSERT_EQ(keys.size(), 5);
  EXPECT_FLOAT_EQ(HipsAt(keys[0]), -350.0f);
  EXPECT_FLOAT_EQ(HipsAt(keys[1]), -360.0f);
  EXPECT_FLOAT_EQ(HipsAt(keys[2]), -710.0f);
  EXPECT_FLOAT_EQ(HipsAt(keys[3]), -720.0f);
  EXPECT_FLOAT_EQ(HipsAt(keys[4]), -720.0f);
}

TEST(Made, HitsAThrownTargetInTheAirAndSlamsItDownToTheGround) {
  const nanommo::SkillTable skills = Moves();
  const Composed& made = Made(skills, {kLaunch, kSlash, kSlam});
  EXPECT_EQ(made.steps[1].carry, Carry::kAirborne);
  EXPECT_EQ(made.steps[1].damage, 12u);
  EXPECT_EQ(made.steps[2].carry, Carry::kAirborne);
  EXPECT_EQ(made.steps[2].damage, 38u);
  const auto& keys = made.skill.look().move().keys();
  EXPECT_FLOAT_EQ(keys[1].lift(), 1.0f);
  EXPECT_FLOAT_EQ(keys[2].lift(), 1.4f);
  EXPECT_FLOAT_EQ(keys[3].lift(), -0.3f);
  EXPECT_FLOAT_EQ(keys[4].lift(), 0.0f);
  EXPECT_TRUE(made.skill.look().art().empty());
}

TEST(Made, OneInTheAirComesDownBeforeTheEnd) {
  const nanommo::SkillTable skills = Moves();
  for (const std::vector<uint32_t>& beats :
       {std::vector<uint32_t>{kSlash, kLaunch},
        std::vector<uint32_t>{kLaunch, kSlash},
        std::vector<uint32_t>{kSlash, kLeap},
        std::vector<uint32_t>{kLeap, kLaunch}}) {
    const Composed& made = Made(skills, beats);
    const auto& keys = made.skill.look().move().keys();
    EXPECT_LT(keys[keys.size() - 2].lift(), 0.0f);
    EXPECT_FLOAT_EQ(keys[keys.size() - 1].lift(), 0.0f);
  }
}

TEST(Made, ALeapCarriesItsReachAndStrengthIntoTheNextMove) {
  const nanommo::SkillTable skills = Moves();
  const Composed& made = Made(skills, {kLeap, kSlam});
  EXPECT_EQ(made.steps[0].damage, 0u);
  EXPECT_EQ(made.steps[1].carry, Carry::kMomentum);
  EXPECT_EQ(made.steps[1].damage, 38u);
  const nanommo::skills::Effect& effect = made.skill.effect();
  EXPECT_FLOAT_EQ(effect.strides().rbegin()->ahead(), 3.0f);
  EXPECT_EQ(effect.strides().rbegin()->at_ms(), effect.blows(0).at_ms());
  EXPECT_FLOAT_EQ(effect.reach(), 6.0f);
  EXPECT_TRUE(effect.all());
}

TEST(Made, AnElementColorsTheMovesAndShowsAtTheLastBlow) {
  const nanommo::SkillTable skills = Moves();
  const Composed& made = Made(skills, {kSlash, kStab}, kFire);
  EXPECT_EQ(made.skill.look().element(), kFire);
  EXPECT_EQ(made.skill.effect().burn(), 5u);
  EXPECT_EQ(made.steps[0].damage, 5u);
  ASSERT_EQ(made.skill.look().art_size(), 2);
  EXPECT_EQ(made.skill.look().art(0).color(), 0xFF0000FFu);
  EXPECT_EQ(made.skill.look().art(1).kind(), nanommo::skills::Fx::FLAMES);
  EXPECT_EQ(made.skill.look().art(1).from_ms(), 600u + 20u);
}

TEST(Made, RestsLongerTheHarderAndTheWiderItHits) {
  const nanommo::SkillTable skills = Moves();
  const auto rests = [&](std::vector<uint32_t> beats) {
    return Made(skills, std::move(beats)).skill.cooldown_ms();
  };
  EXPECT_EQ(rests({kSlash, kLeap}), 4000u);
  EXPECT_EQ(rests({kStab, kSlash, kStab}) % 500, 0u);
  EXPECT_GT(rests({kStab, kSlash, kStab}), rests({kStab, kSlash}));
  EXPECT_GT(rests({kSlash, kSpin}), rests({kSlash, kStab}));
}

TEST(Made, RefusesABeatThatHasABlowPastItsEnd) {
  const absl::StatusOr<nanommo::SkillTable> skills = nanommo::ParseSkills(R"pb(
    beats {
      id: 1
      name: "Slash"
      level: 1
      cut {
        ms: 400
        blows { at_ms: 500 damage: 10 reach: 2 }
        move { keys { at_ms: 400 } }
      }
    }
  )pb");
  EXPECT_FALSE(skills.ok());
}

class MadeContent : public ::testing::Test {
 protected:
  void ForEachRecipe(auto&& check) const {
    const auto& beats = skills_.made->beats();
    for (const auto& [first, one] : beats) {
      for (const auto& [second, two] : beats) {
        for (const auto& [third, three] : beats) {
          for (const uint32_t element : {0u, 4u, 5u, 6u}) {
            check(MadeRecipe{.beats = {first, second, third},
                             .element = element});
          }
        }
      }
    }
  }

  const nanommo::SkillTable skills_ =
      nanommo::ReadContent(NANOMMO_CONTENT)->skills;
};

TEST_F(MadeContent, NamesEachRecipeInLettersThatTheServerTakes) {
  ForEachRecipe([&](const MadeRecipe& recipe) {
    const nanommo::skills::Skill* skill =
        nanommo::FindSkill(skills_, nanommo::MadeId(recipe));
    ASSERT_NE(skill, nullptr);
    const std::string& name = skill->name();
    EXPECT_GE(name.size(), 3u);
    EXPECT_LE(name.size(), 20u) << name;
    EXPECT_TRUE(std::ranges::all_of(name, [](char c) {
      return c == ' ' || absl::ascii_isalpha(static_cast<unsigned char>(c));
    })) << name;
  });
  EXPECT_EQ(Made(skills_, {1, 1, 1}).skill.name(), "Triple Slash");
  EXPECT_EQ(Made(skills_, {2, 1, 6}, 4).skill.name(), "Fire Rising Cut Slam");
  EXPECT_EQ(Made(skills_, {2, 1, 2}, 6).skill.name(), "Rising Cut Slash");
}

TEST_F(MadeContent, EachRecipeEndsOnTheGroundWithItsKeysInOrder) {
  ForEachRecipe([&](const MadeRecipe& recipe) {
    const nanommo::skills::Skill* skill =
        nanommo::FindSkill(skills_, nanommo::MadeId(recipe));
    ASSERT_NE(skill, nullptr);
    const auto& keys = skill->look().move().keys();
    for (int i = 1; i < keys.size(); ++i) {
      EXPECT_LT(keys[i - 1].at_ms(), keys[i].at_ms());
      EXPECT_LT(std::abs(HipsAt(keys[i]) - HipsAt(keys[i - 1])), 400.0f);
    }
    EXPECT_FLOAT_EQ(keys.rbegin()->lift(), 0.0f);
    EXPECT_LT(keys[keys.size() - 2].lift(), 0.0f);
    EXPECT_EQ(keys.rbegin()->at_ms(), skill->effect().cast_ms());
    const auto& strides = skill->effect().strides();
    for (int i = 1; i < strides.size(); ++i) {
      EXPECT_LE(strides[i - 1].at_ms(), strides[i].at_ms());
      EXPECT_LE(strides[i - 1].ahead(), strides[i].ahead());
    }
  });
}

}  // namespace
