#include "client/figures/fx.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include <raylib.h>
#include <raymath.h>
#include "absl/status/statusor.h"
#include "gtest/gtest.h"

#include "client/figures/animator.h"
#include "client/platform/window.h"
#include "client/scenery/tread.h"
#include "common/content/skills.h"
#include "common/terrain/terrain.h"

namespace {

using nanommo::Figure;
using nanommo::Fx;

class FxTest : public testing::Test {
 protected:
  void SetUp() override {
    absl::StatusOr<std::unique_ptr<nanommo::Window>> window =
        nanommo::Window::Create("test", 64, 64,
                                nanommo::Window::Visibility::kHidden);
    ASSERT_TRUE(window.ok());
    window_ = *std::move(window);
  }

  static std::unique_ptr<Fx> Of(std::string_view text) {
    const absl::StatusOr<nanommo::SkillTable> skills =
        nanommo::ParseSkills(text);
    EXPECT_TRUE(skills.ok()) << skills.status();
    return std::make_unique<Fx>(*skills);
  }

  static Figure Casting(uint32_t id, float time) {
    return {.id = id,
            .to = nanommo::protocol::MOTION_SKILL,
            .to_skill = 1,
            .to_time = time};
  }

 private:
  std::unique_ptr<nanommo::Window> window_;
};

TEST_F(FxTest, LastUntilTheSkillsFxAreOver) {
  const std::unique_ptr<Fx> fx = Of(R"pb(
    skills {
      id: 1
      name: "Glow"
      level: 1
      effect { cast_ms: 500 }
      look { fx { kind: GLOW from_ms: 200 for_ms: 800 size: 1 } }
    }
  )pb");
  Figure player = Casting(1, 0.0f);

  fx->Update({player}, 0.0f);
  EXPECT_EQ(fx->casts(), 1u);

  player.to = nanommo::protocol::MOTION_IDLE;
  player.to_skill = 0;
  fx->Update({player}, 0.6f);
  EXPECT_EQ(fx->casts(), 1u);
  fx->Update({player}, 0.6f);
  EXPECT_EQ(fx->casts(), 0u);
}

constexpr std::string_view kNova = R"pb(
  skills {
    id: 1
    name: "Nova"
    level: 1
    effect { cast_ms: 500 }
    look {
      fx { kind: RING from_ms: 200 for_ms: 300 size: 4 }
      art { kind: SHOCK from_ms: 200 for_ms: 300 size: 4 }
      art { kind: SNOWFLAKE from_ms: 200 for_ms: 500 stay_ms: 900 size: 3 }
      art { kind: LIGHT from_ms: 200 for_ms: 100 stay_ms: 900 size: 6 }
    }
  }
)pb";

TEST_F(FxTest, DrawsAPlayerAtTheSpotsAndLeavesThemWhereTheyAre) {
  const std::unique_ptr<Fx> fx = Of(R"pb(
    skills {
      id: 1
      name: "Flash"
      level: 1
      effect { damage: 9 reach: 5 cast_ms: 900 hit_ms: 300 }
      look {
        spots { at_ms: 200 around: 180 off: 1 up: 0.8 }
        spots { at_ms: 600 home: true }
      }
    }
  )pb");
  const Figure wolf = {
      .id = 7, .monster = true, .position = {0.0f, 0.0f, 3.0f}};
  const auto drawn = [&](float time) {
    Figure player = Casting(1, time);
    player.target = 7;
    std::vector<Figure> figures = {player, wolf};
    fx->Update(figures, 0.1f);
    fx->Hold(figures);
    EXPECT_EQ(figures[0].position.z, 0.0f);
    EXPECT_FALSE(figures[1].flit);
    return figures[0].flit;
  };

  EXPECT_FALSE(drawn(0.1f));
  const auto behind = drawn(0.4f);
  ASSERT_TRUE(behind.has_value());
  EXPECT_GT(behind->at.z, 4.0f);
  EXPECT_GT(behind->at.y, 1.0f);
  EXPECT_FALSE(drawn(0.8f));
}

TEST_F(FxTest, TellsOfABlowOnTheFrameItLands) {
  const std::unique_ptr<Fx> fx = Of(R"pb(
    skills {
      id: 1
      name: "Kick"
      level: 1
      effect { damage: 9 reach: 2 cast_ms: 900 hit_ms: 300 }
      look { fx { kind: GLOW for_ms: 800 size: 1 } }
    }
  )pb");
  const Figure wolf = {
      .id = 7, .monster = true, .position = {0.0f, 0.0f, 1.0f}};
  const auto update = [&](float time, float seconds) {
    Figure player = Casting(1, time);
    player.target = 7;
    fx->Update({player, wolf}, seconds);
  };
  update(0.0f, 0.0f);
  update(0.29f, 0.29f);
  EXPECT_TRUE(fx->TakeContacts().empty());

  update(0.31f, 0.02f);

  const std::vector<nanommo::Contact> contacts = fx->TakeContacts();
  ASSERT_EQ(contacts.size(), 1u);
  EXPECT_EQ(contacts[0].struck, std::vector<uint32_t>{7});
  EXPECT_TRUE(fx->TakeContacts().empty());
}

TEST_F(FxTest, HoldsTheRivalsThatABlowLandsOn) {
  const std::unique_ptr<Fx> fx = Of(R"pb(
    skills {
      id: 1
      name: "Sweep"
      level: 1
      effect { damage: 9 reach: 3 all: true cast_ms: 900 hit_ms: 300 push: 0.4 }
      look {
        stop_ms: 100
        fx { kind: GLOW for_ms: 800 size: 1 }
      }
    }
  )pb");
  fx->set_battle(true);
  const auto held = [&](float time, float seconds) {
    Figure player = Casting(1, time);
    player.faction = 1;
    std::vector<Figure> figures = {player,
                                   {.id = 2,
                                    .faction = 2,
                                    .position = {0.0f, 0.0f, 1.0f},
                                    .to = nanommo::protocol::MOTION_IDLE,
                                    .to_time = time},
                                   {.id = 3,
                                    .faction = 1,
                                    .position = {1.0f, 0.0f, 1.0f},
                                    .to = nanommo::protocol::MOTION_IDLE,
                                    .to_time = time}};
    fx->Update(figures, seconds);
    fx->Hold(figures);
    return figures;
  };
  held(0.0f, 0.0f);
  held(0.3f, 0.3f);
  const std::vector<nanommo::Contact> contacts = fx->TakeContacts();
  ASSERT_EQ(contacts.size(), 1u);
  EXPECT_EQ(contacts[0].rivals, std::vector<uint32_t>{2});
  EXPECT_FLOAT_EQ(contacts[0].weight, 1.5f);

  const std::vector<Figure> figures = held(0.4f, 0.1f);

  EXPECT_NEAR(figures[0].to_time, 0.305f, 1e-3f);
  EXPECT_NEAR(figures[1].to_time, 0.305f, 1e-3f);
  EXPECT_NEAR(figures[2].to_time, 0.4f, 1e-3f);
}

TEST_F(FxTest, StaysForAsLongAsItsArtDoes) {
  const std::unique_ptr<Fx> fx = Of(kNova);
  fx->Update({Casting(1, 0.0f)}, 0.0f);
  fx->Update({}, 1.5f);
  EXPECT_EQ(fx->casts(), 1u);
  fx->Update({}, 0.2f);
  EXPECT_EQ(fx->casts(), 0u);
}

TEST_F(FxTest, SendsAWaveOutOnceWhenItSetsOff) {
  const std::unique_ptr<Fx> fx = Of(kNova);
  Figure player = Casting(1, 0.1f);
  player.position = {3.0f, 0.0f, 5.0f};
  fx->Update({player}, 0.0f);
  EXPECT_TRUE(fx->TakeShocks().empty());

  player.to_time = 0.25f;
  fx->Update({player}, 0.15f);
  const std::vector<Fx::Shock> shocks = fx->TakeShocks();
  ASSERT_EQ(shocks.size(), 1u);
  EXPECT_EQ(shocks[0].at.x, 3.0f);
  EXPECT_EQ(shocks[0].reach, 4.0f);

  player.to_time = 0.3f;
  fx->Update({player}, 0.05f);
  EXPECT_TRUE(fx->TakeShocks().empty());
}

TEST_F(FxTest, CelebratesAroundAFigureAndWhereItStood) {
  const nanommo::Terrain terrain;
  const Camera3D camera{.target = {0.0f, 0.0f, 0.0f}};
  const absl::StatusOr<nanommo::SkillTable> skills = nanommo::ParseSkills(R"pb(
    new_level {
      art { kind: LIGHT for_ms: 100 stay_ms: 900 color: 0xFFD766FF size: 6 }
      art { kind: SHOCK at: TARGET from_ms: 200 for_ms: 300 size: 4 }
    }
  )pb");
  ASSERT_TRUE(skills.ok()) << skills.status();
  Fx fx(*skills);
  Figure player{.id = 7, .position = {1.0f, 0.0f, 0.0f}};
  fx.Celebrate(skills->new_level, player);

  player.position.x = 3.0f;
  fx.Update({player}, 0.1f);
  EXPECT_TRUE(fx.TakeShocks().empty());
  std::vector<nanommo::PointLight> lights;
  fx.Lights(camera, nanommo::Grounds(terrain), lights);
  ASSERT_EQ(lights.size(), 1u);
  EXPECT_FLOAT_EQ(lights[0].at.x, 3.0f);

  fx.Update({player}, 0.15f);
  const std::vector<Fx::Shock> shocks = fx.TakeShocks();
  ASSERT_EQ(shocks.size(), 1u);
  EXPECT_FLOAT_EQ(shocks[0].at.x, 1.0f);
  EXPECT_FLOAT_EQ(shocks[0].reach, 4.0f);

  fx.Update({player}, 1.0f);
  EXPECT_TRUE(fx.TakeShocks().empty());
  lights.clear();
  fx.Lights(camera, nanommo::Grounds(terrain), lights);
  EXPECT_TRUE(lights.empty());
}

TEST_F(FxTest, SendsNoMoreWavesInASwingThatOutlastsItsArt) {
  const std::unique_ptr<Fx> fx = Of(kNova);
  Figure player = Casting(1, 0.0f);
  std::size_t waves = 0;
  for (int frame = 0; frame <= 150; ++frame) {
    player.to_time = 0.02f * static_cast<float>(frame);
    fx->Update({player}, frame > 0 ? 0.02f : 0.0f);
    waves += fx->TakeShocks().size();
  }
  EXPECT_EQ(waves, 1u);
}

constexpr std::string_view kEach = R"pb(
  skills {
    id: 1
    name: "Frost"
    level: 1
    effect { cast_ms: 500 hit_ms: 300 reach: 4 damage: 10 all: true }
    look {
      art { kind: SNOWFLAKE at: EACH from_ms: 100 for_ms: 900 size: 3 }
      art { kind: LIGHT at: EACH from_ms: 100 for_ms: 900 size: 6 }
      art { kind: SHOCK at: TARGET from_ms: 300 for_ms: 300 size: 2 }
    }
  }
)pb";

Figure Monster(uint32_t id, Vector3 at) {
  return {.id = id, .monster = true, .position = at};
}

TEST_F(FxTest, PutsAnAreaSkillsHitOnEachThatItStrikes) {
  const std::unique_ptr<Fx> fx = Of(kEach);
  Figure player = Casting(1, 0.2f);
  player.target = 1;
  const std::vector<Figure> monsters = {Monster(1, {0.0f, 0.0f, 3.0f}),
                                        Monster(2, {-2.0f, 0.0f, 0.0f}),
                                        Monster(3, {9.0f, 0.0f, 0.0f})};
  fx->Update({player, monsters[0], monsters[1], monsters[2]}, 0.0f);
  player.to_time = 0.35f;
  fx->Update({player, monsters[0], monsters[1], monsters[2]}, 0.15f);
  const std::vector<Fx::Shock> shocks = fx->TakeShocks();
  ASSERT_EQ(shocks.size(), 2u);
  EXPECT_EQ(shocks[0].at.x, -2.0f);
  EXPECT_EQ(shocks[1].at.z, 3.0f);
}

TEST_F(FxTest, LaysIceUnderEachThatIsAboutToBeHitOrUnderThePlayer) {
  const std::unique_ptr<Fx> fx = Of(kEach);
  std::vector<nanommo::Foot> feet;
  Figure player = Casting(1, 0.9f);
  player.position = {5.0f, 0.0f, 0.0f};
  fx->Update({player}, 0.0f);
  fx->Press(feet);
  ASSERT_EQ(feet.size(), 1u);
  EXPECT_EQ(feet[0].at.x, 5.0f);
  EXPECT_FLOAT_EQ(feet[0].radius, 3.0f);

  const std::unique_ptr<Fx> among = Of(kEach);
  feet.clear();
  among->Update(
      {player, Monster(1, {6.0f, 0.0f, 0.0f}), Monster(2, {5.0f, 0.0f, 3.0f})},
      0.0f);
  among->Press(feet);
  std::erase_if(feet, [](const nanommo::Foot& foot) { return foot.inner > 0; });
  ASSERT_EQ(feet.size(), 2u);
  EXPECT_EQ(feet[0].at.x, 6.0f);
  EXPECT_EQ(feet[1].at.y, 3.0f);
  EXPECT_LT(feet[0].radius, 2.0f);
}

TEST_F(FxTest, KeepsTheIceWhereItIsAndTheLightOnTheMonster) {
  const std::unique_ptr<Fx> fx = Of(kEach);
  const nanommo::Terrain terrain;
  const Camera3D camera{.target = {0.0f, 0.0f, 0.0f}};
  Figure player = Casting(1, 0.15f);
  fx->Update({player, Monster(1, {2.0f, 0.0f, 0.0f})}, 0.0f);
  player.to_time = 0.25f;
  fx->Update({player, Monster(1, {3.0f, 0.0f, 0.0f})}, 0.1f);

  std::vector<nanommo::Foot> feet;
  fx->Press(feet);
  ASSERT_EQ(feet.size(), 1u);
  EXPECT_EQ(feet[0].at.x, 2.0f);
  std::vector<nanommo::PointLight> lights;
  fx->Lights(camera, nanommo::Grounds(terrain), lights);
  ASSERT_EQ(lights.size(), 1u);
  EXPECT_EQ(lights[0].at.x, 3.0f);
}

TEST_F(FxTest, PressesTheGrassUnderWhatLiesOnIt) {
  const std::unique_ptr<Fx> fx = Of(kNova);
  std::vector<nanommo::Foot> feet;
  fx->Update({Casting(1, 0.1f)}, 0.0f);
  fx->Press(feet);
  EXPECT_TRUE(feet.empty());

  fx->Update({Casting(1, 0.6f)}, 0.5f);
  fx->Press(feet);
  ASSERT_EQ(feet.size(), 1u);
  EXPECT_FLOAT_EQ(feet[0].radius, 3.0f);
  EXPECT_FLOAT_EQ(feet[0].weight, 1.0f);
}

TEST_F(FxTest, PressesTheGrassAsFarAsTheOutlineIsDrawn) {
  const std::unique_ptr<Fx> fx = Of(R"pb(
    skills {
      id: 1
      name: "Nova"
      level: 1
      effect { cast_ms: 1500 }
      look {
        art {
          kind: SNOWFLAKE
          from_ms: 200
          for_ms: 1200
          stay_ms: 900
          size: 3
          drawn_ms: 800
        }
      }
    }
  )pb");
  const auto pressed = [&](float time, float seconds) {
    fx->Update({Casting(1, time)}, seconds);
    std::vector<nanommo::Foot> feet;
    fx->Press(feet);
    return feet.empty() ? 0.0f : feet[0].radius;
  };
  EXPECT_EQ(pressed(0.1f, 0.0f), 0.0f);
  const float early = pressed(0.4f, 0.3f);
  const float later = pressed(0.8f, 0.4f);
  EXPECT_GT(early, 0.0f);
  EXPECT_GT(later, early);
  EXPECT_LT(later, 3.0f);
  EXPECT_FLOAT_EQ(pressed(1.0f, 0.2f), 3.0f);
}

constexpr std::string_view kBomb = R"pb(
  skills {
    id: 1
    name: "Bomb"
    level: 1
    effect {
      cast_ms: 900
      damage: 9
      reach: 9
      blast: 3
      blows { at_ms: 200 }
    }
    look {
      fx { kind: SHAKE at: TARGET from_ms: 200 for_ms: 300 size: 1 }
      art {
        kind: FLASH
        from_ms: 200
        for_ms: 60
        color: 0xFFF1CFFF
        shades: [ 0x3A0C12FF ]
      }
      art { kind: LIGHT at: TARGET from_ms: 200 for_ms: 500 size: 6 }
    }
  }
)pb";

TEST_F(FxTest, FlashesForTheCasterAlone) {
  const std::unique_ptr<Fx> fx = Of(kBomb);
  Figure player = Casting(1, 0.21f);

  fx->Update({player}, 0.0f);
  EXPECT_FALSE(fx->Flash().has_value());

  player.you = true;
  fx->Update({player}, 0.0f);
  const auto flash = fx->Flash();
  ASSERT_TRUE(flash.has_value());
  EXPECT_EQ(ColorToInt(flash->dark), ColorToInt(GetColor(0x3A0C12FF)));

  player.to_time = 0.27f;
  fx->Update({player}, 0.06f);
  EXPECT_FALSE(fx->Flash().has_value());
}

TEST_F(FxTest, KeepsABlastWhereItsFirstBlowWas) {
  const std::unique_ptr<Fx> fx = Of(kBomb);
  Figure player = Casting(1, 0.1f);
  player.target = 7;
  Figure wolf = {.id = 7, .monster = true, .position = {4.0f, 0.0f, 0.0f}};
  fx->Update({player, wolf}, 0.0f);
  player.to_time = 0.3f;
  fx->Update({player, wolf}, 0.2f);

  wolf.position.x = 8.0f;
  player.to_time = 0.4f;
  fx->Update({player, wolf}, 0.1f);

  std::vector<nanommo::PointLight> lights;
  const nanommo::Terrain terrain;
  fx->Lights({}, nanommo::Grounds(terrain), lights);
  ASSERT_EQ(lights.size(), 1u);
  EXPECT_EQ(lights[0].at.x, 4.0f);
}

TEST_F(FxTest, ShakesTheCameraOfTheCasterAlone) {
  const std::unique_ptr<Fx> fx = Of(kBomb);
  Figure caster = Casting(1, 0.21f);
  fx->Update({caster}, 0.0f);
  EXPECT_EQ(Vector3Length(fx->Shake()), 0.0f);

  caster.you = true;
  fx->Update({caster}, 0.0f);
  const float alone = Vector3Length(fx->Shake());
  EXPECT_GT(alone, 0.0f);
  EXPECT_LT(alone, 0.2f);

  fx->Update({caster, Casting(2, 0.21f), Casting(3, 0.21f)}, 0.0f);
  EXPECT_FLOAT_EQ(Vector3Length(fx->Shake()), alone);
}

TEST_F(FxTest, PutsAHarvestsArtOnItsNode) {
  const std::unique_ptr<Fx> fx = Of(R"pb(
    skills {
      id: 1
      name: "Swing"
      level: 1
      effect { cast_ms: 900 }
      look { art { kind: LIGHT at: HARVEST from_ms: 0 for_ms: 400 size: 6 } }
    }
  )pb");
  const nanommo::Terrain terrain;
  const Camera3D camera{.target = {0.0f, 0.0f, 0.0f}};
  Figure miner = Casting(1, 0.1f);
  std::vector<nanommo::PointLight> lights;
  fx->Update({miner}, 0.0f);
  fx->Lights(camera, nanommo::Grounds(terrain), lights);
  EXPECT_TRUE(lights.empty());

  miner.harvested = nanommo::Reaped{.at = {2.0f, 0.0f, 1.0f}, .color = WHITE};
  fx->Update({miner}, 0.0f);
  fx->Lights(camera, nanommo::Grounds(terrain), lights);
  ASSERT_EQ(lights.size(), 1u);
  EXPECT_FLOAT_EQ(lights[0].at.x, 2.0f);
  EXPECT_FLOAT_EQ(lights[0].at.z, 1.0f);
}

TEST_F(FxTest, LightsTheGroundByAFewOfTheCastsInACrowd) {
  const std::unique_ptr<Fx> fx = Of(kNova);
  const nanommo::Terrain terrain;
  const Camera3D camera{.target = {0.0f, 0.0f, 0.0f}};
  std::vector<Figure> crowd = {Casting(1, 0.35f), Casting(2, 0.35f)};
  fx->Update(crowd, 0.0f);
  std::vector<nanommo::PointLight> two;
  fx->Lights(camera, nanommo::Grounds(terrain), two);
  EXPECT_EQ(two.size(), 2u);

  for (uint32_t id = 3; id < 40; ++id) {
    crowd.push_back(Casting(id, 0.35f));
    crowd.back().position.x = 0.1f * static_cast<float>(id);
  }
  fx->Update(crowd, 0.0f);
  std::vector<nanommo::PointLight> few;
  fx->Lights(camera, nanommo::Grounds(terrain), few);
  ASSERT_EQ(few.size(), 4u);
  for (const nanommo::PointLight& light : few) {
    EXPECT_LT(light.at.x, 0.45f);
  }
}

}  // namespace
