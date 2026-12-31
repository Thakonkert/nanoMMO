#include "client/net/local_connection.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <thread>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/made.h"
#include "common/terrain/lands.h"

namespace {
using nanommo::InWorld;
using nanommo::LandNamed;
using nanommo::LocalConnection;
namespace protocol = nanommo::protocol;

const nanommo::Content& GamesContent() {
  static const nanommo::Content content =
      *nanommo::ReadContent(NANOMMO_CONTENT);
  return content;
}

class LocalConnectionTest : public testing::Test {
 protected:
  ~LocalConnectionTest() override { nanommo::JoinLands(false); }

  /// Polls until the world has moved on by `ticks`.
  static void Run(LocalConnection& link, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
      link.Poll();
    }
  }
};

TEST_F(LocalConnectionTest, HasALandAloneAroundItsMiddle) {
  const int ashlands = LandNamed("Ashlands");
  LocalConnection link(GamesContent(), "Ada", ashlands);
  Run(link, 2);
  EXPECT_FALSE(link.world().joined());
  EXPECT_EQ(link.world().land(), ashlands);
}

TEST_F(LocalConnectionTest, HasTheJoinedLandsAroundOneAnother) {
  const int ashlands = LandNamed("Ashlands");
  LocalConnection link(GamesContent(), "Ada", ashlands, true);
  Run(link, 2);
  const protocol::World& world = link.world();
  EXPECT_TRUE(world.joined());
  EXPECT_EQ(world.land(), ashlands);
  EXPECT_GT(InWorld(ashlands, {}).z, 400.0f);
}

TEST_F(LocalConnectionTest, LeavesTheCryptApart) {
  const int crypt = LandNamed("Crypt");
  LocalConnection link(GamesContent(), "Ada", crypt, true);
  Run(link, 2);
  EXPECT_FALSE(link.world().joined());
  EXPECT_EQ(link.world().land(), crypt);
}

TEST_F(LocalConnectionTest, GivesThePlayerALookOfTheDesigner) {
  LocalConnection link(GamesContent(), "Ada", LandNamed("Meadows"));
  Run(link, 2);
  ASSERT_EQ(link.world().players_size(), 1);
  const protocol::Looks& looks = link.world().players(0).looks();
  const auto& preset = GamesContent().figures.presets(0);
  EXPECT_EQ(looks.hair(), preset.hair());
  EXPECT_EQ(looks.eye_lines(), preset.eye_lines());
  EXPECT_EQ(looks.mouth(), preset.mouth());
}

TEST_F(LocalConnectionTest, StartsTheQuestsOverOffline) {
  LocalConnection link(GamesContent(), "Ada");
  Run(link, 2);
  const auto starting = std::ranges::find_if(
      GamesContent().quests,
      [](const auto& each) { return each.second.starts(); });
  ASSERT_NE(starting, GamesContent().quests.end());
  ASSERT_TRUE(link.quests().on().contains(starting->first));
  protocol::Input input;
  input.set_give_up(starting->first);
  link.Send(input);
  Run(link, 2);
  ASSERT_FALSE(link.quests().on().contains(starting->first));

  input.Clear();
  input.set_start_over("Ada");
  link.Send(input);
  Run(link, 2);
  EXPECT_TRUE(link.quests().on().contains(starting->first));
}

TEST_F(LocalConnectionTest, DesignsASkillOutOfMovesOffline) {
  LocalConnection link(GamesContent(), "Ada");
  Run(link, 2);
  protocol::Input input;
  input.mutable_design()->add_beats(5);
  input.mutable_design()->add_beats(6);
  input.mutable_design()->set_name("Meteor");
  link.Send(input);
  Run(link, 22);
  const uint32_t id = nanommo::MadeId({.beats = {5, 6}});
  EXPECT_TRUE(std::ranges::contains(link.world().skills(), id));
  EXPECT_EQ(link.world().designs().at(id), "Meteor");
}

}  // namespace
