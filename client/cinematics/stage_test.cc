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
