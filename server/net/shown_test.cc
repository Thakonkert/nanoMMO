#include "server/net/shown.h"

#include <chrono>
#include <optional>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/protocol/messages.h"
#include "common/protocol/nanommo.pb.h"
#include "common/terrain/coordinate.h"
#include "common/terrain/lands.h"
#include "server/world/world.h"

TEST(Shown, TellsAPlayerTheirOwnPartWithTheLastInputApplied) {
  nanommo::Player player{.name = "alice", .x = 2.0f, .z = -1.0f};
  player.skills = {3};

  const nanommo::protocol::World you = nanommo::YouIn(7, player, 99, 1, 12);
  EXPECT_EQ(you.you(), 7u);
  EXPECT_EQ(you.seed(), 99u);
  EXPECT_EQ(you.land(), 1u);
  EXPECT_EQ(you.acked(), 12u);
  ASSERT_EQ(you.skills_size(), 1);
  EXPECT_EQ(you.skills(0), 3u);
  ASSERT_EQ(you.players_size(), 1);
  EXPECT_EQ(you.players(0).x_cm(), 200);
  EXPECT_TRUE(you.players(0).name().empty());

  EXPECT_EQ(nanommo::YouIn(7, player, 99, 1, std::nullopt).acked(), 0u);

  EXPECT_FALSE(you.has_crafting());
  player.crafting = 2;
  player.crafted = std::chrono::milliseconds(4000);
  const nanommo::protocol::World making =
      nanommo::YouIn(7, player, 99, 1, std::nullopt);
  EXPECT_EQ(making.crafting().recipe(), 2u);
  EXPECT_EQ(making.crafting().done(), 4000u);
}

TEST(Shown, MarksAPlaceFromTheCenterOfItsLand) {
  ASSERT_TRUE(nanommo::ReadContent(NANOMMO_CONTENT).ok());
  const int ashlands = nanommo::LandNamed("Ashlands");
  const nanommo::Position at{.x = 12.5f, .z = -40.25f};
  for (const bool joined : {false, true}) {
    nanommo::JoinLands(joined);
    nanommo::Player player{.name = "alice", .land = ashlands};
    nanommo::MoveTo(player, nanommo::InWorld(ashlands, at));
    const nanommo::protocol::Mark mark = nanommo::MarkOf(player);
    EXPECT_EQ(mark.land(), static_cast<uint32_t>(ashlands));
    EXPECT_FLOAT_EQ(mark.x(), 12.5f);
    EXPECT_FLOAT_EQ(mark.z(), -40.25f);
  }
  nanommo::JoinLands(false);
}

TEST(Shown, ShowsThePlayersTheBlowsAndNotTheirQuests) {
  const std::optional<nanommo::protocol::Event> hit =
      nanommo::ForPlayers({.kind = nanommo::Event::Kind::kHit,
                           .player_id = 3,
                           .monster_id = 9,
                           .amount = 15,
                           .result = nanommo::protocol::HIT_CRITICAL});
  ASSERT_TRUE(hit.has_value());
  EXPECT_EQ(hit->kind(), nanommo::protocol::EVENT_HIT);
  EXPECT_EQ(hit->player(), 3u);
  EXPECT_EQ(hit->monster(), 9u);
  EXPECT_EQ(hit->amount(), 15u);
  EXPECT_EQ(hit->result(), nanommo::protocol::HIT_CRITICAL);

  const std::optional<nanommo::protocol::Event> hurt =
      nanommo::ForPlayers({.kind = nanommo::Event::Kind::kHurt,
                           .player_id = 4,
                           .amount = 12,
                           .striker = 3});
  ASSERT_TRUE(hurt.has_value());
  EXPECT_EQ(hurt->kind(), nanommo::protocol::EVENT_HURT);
  EXPECT_EQ(hurt->player(), 4u);
  EXPECT_EQ(hurt->striker(), 3u);
  EXPECT_EQ(hurt->amount(), 12u);
  EXPECT_EQ(hurt->result(), nanommo::protocol::HIT_NORMAL);

  const std::optional<nanommo::protocol::Event> level = nanommo::ForPlayers(
      {.kind = nanommo::Event::Kind::kLevel, .player_id = 3, .level = 7});
  ASSERT_TRUE(level.has_value());
  EXPECT_EQ(level->kind(), nanommo::protocol::EVENT_LEVEL);
  EXPECT_EQ(level->amount(), 7u);

  const std::optional<nanommo::protocol::Event> death =
      nanommo::ForPlayers({.kind = nanommo::Event::Kind::kDeath,
                           .player_id = 3,
                           .cause = nanommo::Msg("You burned to death.")});
  ASSERT_TRUE(death.has_value());
  EXPECT_EQ(death->kind(), nanommo::protocol::EVENT_DEATH);
  EXPECT_EQ(death->message().text(), "You burned to death.");

  EXPECT_FALSE(
      nanommo::ForPlayers({.kind = nanommo::Event::Kind::kTake, .player_id = 3})
          .has_value());
}

TEST(Shown, TellsWhereAnNpcWalksAndWhenItIsThere) {
  nanommo::Npc npc{.kind = 1,
                   .x = 1.0f,
                   .z = 2.0f,
                   .pace = 1.5f,
                   .round = {{.at = {.x = 4.0f, .z = -2.0f}}, {.at = {}}}};
  EXPECT_EQ(nanommo::ToProtocol(9, npc).arrives_in(), 0u);
  EXPECT_EQ(nanommo::ToProtocol(9, npc).to_x_cm(), 0);
  npc.walks = true;
  npc.heeds = 7;
  const nanommo::protocol::Npc sent = nanommo::ToProtocol(9, npc);
  EXPECT_EQ(sent.x_cm(), 100);
  EXPECT_EQ(sent.to_x_cm(), 300);
  EXPECT_EQ(sent.to_z_cm(), -400);
  EXPECT_NEAR(sent.arrives_in(), 3334.0, 1.0);
  EXPECT_EQ(sent.heeds(), 7u);
}
