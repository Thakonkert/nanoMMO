#include "client/cinematics/stage.h"

#include <google/protobuf/text_format.h>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/terrain/terrain.h"

namespace nanommo::cinema {
namespace {

const Content& GamesContent() {
  static const Content content = *ReadContent(NANOMMO_CONTENT);
  return content;
}

Shot ShotOf(const char* text) {
  Shot shot;
  EXPECT_TRUE(google::protobuf::TextFormat::ParseFromString(text, &shot));
  return shot;
}

TEST(StageTest, RunsFilmTimeAtTheSpeedOfTheShot) {
  const Shot shot = ShotOf(R"pb(
    seconds: 4
    from: 2
    pace { at: 0 speed: 0.5 }
  )pb");
  Clock clock(shot);
  EXPECT_FLOAT_EQ(clock.game(), 2.0f);
  EXPECT_FLOAT_EQ(clock.Advance(1.0f), 0.5f);
  EXPECT_FLOAT_EQ(clock.film(), 1.0f);
  EXPECT_FLOAT_EQ(clock.game(), 2.5f);
}

TEST(StageTest, AnNpcMakesItsGesturesAtTheirTimes) {
  const Shot shot = ShotOf(R"pb(
    land: "Meadows"
    seconds: 9
    npcs {
      kind: 3
      at { x: 4 z: 5 }
      gestures { at: 2 emote: 1 }
    }
  )pb");
  Stage stage(shot, GamesContent());
  const protocol::World before = stage.At(1.0f);
  ASSERT_EQ(before.npcs_size(), 1);
  EXPECT_EQ(before.npcs(0).emote(), 0u);
  EXPECT_FLOAT_EQ(before.npcs(0).drawn_x(), 4.0f);
  EXPECT_EQ(stage.At(2.2f).npcs(0).emote(), 1u);
}

TEST(StageTest, APlayerWalksToTheNextPoint) {
  const Shot shot = ShotOf(R"pb(
    land: "Meadows"
    seconds: 9
    players {
      id: 1
      at { x: 0 z: 0 }
      legs {
        at: 1
        to { x: 0 z: 6 }
      }
    }
  )pb");
  Stage stage(shot, GamesContent());
  EXPECT_FLOAT_EQ(stage.At(0.5f).players(0).drawn_z(), 0.0f);
  const float underway = stage.At(1.5f).players(0).drawn_z();
  EXPECT_GT(underway, 0.0f);
  EXPECT_LT(underway, 6.0f);
  EXPECT_FLOAT_EQ(stage.At(8.0f).players(0).drawn_z(), 6.0f);
}

TEST(StageTest, APlayerTurnsToTheRivalThatTheyStrike) {
  const Shot shot = ShotOf(R"pb(
    land: "Meadows"
    seconds: 9
    battle: true
    players {
      id: 1
      at { x: 0 z: 0 }
      faction: 1
      weapon: 1
      casts { at: 1 skill: 5 target_player: 2 }
    }
    players {
      id: 2
      at { x: 2 z: 0 }
      faction: 3
    }
  )pb");
  Stage stage(shot, GamesContent());
  EXPECT_FLOAT_EQ(stage.At(0.5f).players(0).yaw(), 0.0f);
  const protocol::World struck = stage.At(1.2f);
  EXPECT_EQ(struck.players(0).motion(), protocol::MOTION_SKILL);
  EXPECT_EQ(struck.players(0).target_player(), 2u);
  EXPECT_NEAR(struck.players(0).yaw(), PI / 2.0f, 1e-4f);
}

TEST(StageTest, TheDeadStayWhereTheyFell) {
  const Shot shot = ShotOf(R"pb(
    land: "Meadows"
    seconds: 9
    players {
      id: 1
      at { x: 0 z: 0 }
      weapon: 1
      dies: 2
      legs {
        at: 1
        to { x: 0 z: 30 }
      }
      casts { at: 3 skill: 5 }
    }
  )pb");
  Stage stage(shot, GamesContent());
  const protocol::World alive = stage.At(1.9f);
  EXPECT_GT(alive.players(0).health(), 0u);
  EXPECT_NE(alive.players(0).motion(), protocol::MOTION_DEAD);
  const protocol::World fallen = stage.At(2.0f);
  const protocol::World later = stage.At(3.2f);
  EXPECT_EQ(later.players(0).health(), 0u);
  EXPECT_EQ(later.players(0).motion(), protocol::MOTION_DEAD);
  EXPECT_FLOAT_EQ(later.players(0).drawn_z(), fallen.players(0).drawn_z());
}

TEST(StageTest, FactionsFightInABattleAndInCampusMartius) {
  GamesContent();
  EXPECT_FALSE(HasBattle(ShotOf(R"pb(land: "Meadows")pb")));
  EXPECT_TRUE(HasBattle(ShotOf(R"pb(land: "Meadows" battle: true)pb")));
  EXPECT_TRUE(HasBattle(ShotOf(R"pb(land: "Campus Martius")pb")));
}

TEST(StageTest, AFlightOverTheSeaKeepsItsHeightOverDeepWater) {
  const Shot shot = ShotOf(R"pb(
    land: "Candlemere"
    seconds: 1
    players {
      id: 1
      at { x: -20 z: -226 up: 1.5 sea: true }
    }
  )pb");
  Stage stage(shot, GamesContent());
  const Terrain terrain = TerrainOf(GamesContent().world, LandOf(shot));
  const Position at{.x = -20.0f, .z = -226.0f};
  ASSERT_LT(terrain.Height(-20.0f, -226.0f), terrain.Rest(at));
  protocol::World world = stage.At(0.0f);
  Level(shot, terrain, world);
  EXPECT_NEAR(terrain.Rest(at) + world.players(0).drawn_height(),
              Terrain::kSeaLevel + 1.5f, 0.01f);
}

}  // namespace
}  // namespace nanommo::cinema
