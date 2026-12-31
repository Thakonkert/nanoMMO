#include "common/content/seats.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

#include <gtest/gtest.h>

#include "common/content/content.h"

namespace nanommo {
namespace {

world::Land LandCalled(const Content& content, std::string_view name) {
  return *std::ranges::find(content.world.lands(), name, &world::Land::name);
}

TEST(Seats, HaveIdsInOrder) {
  const Content content = *ReadContent(NANOMMO_CONTENT);
  for (const world::Land& land : content.world.lands()) {
    const std::vector<Seat> seats = SeatsOf(land);
    for (std::size_t k = 0; k < seats.size(); ++k) {
      EXPECT_EQ(seats[k].id, k + 1) << land.name();
      EXPECT_GT(seats[k].height, 0.3f) << land.name();
      EXPECT_LT(seats[k].height, 0.7f) << land.name();
    }
  }
}

TEST(Seats, HaveAPoseEach) {
  const Content content = *ReadContent(NANOMMO_CONTENT);
  for (const auto seated :
       {skills::Emote::BENCH, skills::Emote::TABLE, skills::Emote::ARMS}) {
    EXPECT_TRUE(Sits(content.emotes, SeatedEmote(content.emotes, seated)));
  }
}

TEST(Seats, OfTheTownFaceAwayFromTheBackOfABench) {
  world::Land land;
  world::Building& bench = *land.mutable_town()->add_buildings();
  bench.set_x(4.0f);
  bench.set_z(2.0f);
  bench.set_facing(90.0f);
  bench.mutable_prop()->set_kind(world::Prop::BENCH);

  const std::vector<Seat> seats = SeatsOf(land);
  ASSERT_EQ(seats.size(), 2u);
  EXPECT_NEAR(seats[0].yaw, std::numbers::pi / 2.0, 1e-4);
  EXPECT_NEAR(seats[0].at.x, 4.0f, 1e-4f);
  EXPECT_NEAR(std::abs(seats[0].at.z - seats[1].at.z), 0.72f, 1e-3f);
  EXPECT_EQ(YawOn(seats[0], {.x = 0.0f, .z = 2.0f}), seats[0].yaw);
}

TEST(Seats, OnAChairFaceTheFigure) {
  world::Land land;
  world::Building& figure = *land.mutable_town()->add_buildings();
  figure.mutable_automaton()->set_name("chess player");
  figure.mutable_automaton()->mutable_chair()->set_ahead(0.8f);
  figure.mutable_automaton()->mutable_chair()->set_height(0.46f);

  const std::vector<Seat> seats = SeatsOf(land);
  ASSERT_EQ(seats.size(), 1u);
  EXPECT_NEAR(seats[0].at.z, -0.8f, 1e-4f);
  EXPECT_NEAR(std::sin(seats[0].yaw), 0.0f, 1e-4f);
  EXPECT_NEAR(std::cos(seats[0].yaw), 1.0f, 1e-4f);
}

TEST(Seats, OfTheGreatHallFaceTheirTables) {
  const Content content = *ReadContent(NANOMMO_CONTENT);
  const world::Land land = LandCalled(content, "Candlemere");
  const std::vector<Seat> seats = SeatsOf(land);
  int at_tables = 0;
  int thrones = 0;
  for (const Seat& seat : seats) {
    thrones += seat.kind == Seat::Kind::kThrone ? 1 : 0;
    if (seat.seated == skills::Emote::TABLE) {
      ++at_tables;
      EXPECT_FALSE(seat.both);
    }
  }
  EXPECT_GT(at_tables, 200);
  EXPECT_GE(thrones, 9);
}

TEST(Seats, WithoutABackFaceTheSideThatAPlayerCameFrom) {
  const Seat seat{.at = {.x = 1.0f, .z = 1.0f}, .yaw = 0.0f, .both = true};
  EXPECT_EQ(YawOn(seat, {.x = 1.0f, .z = 2.0f}), 0.0f);
  EXPECT_NEAR(YawOn(seat, {.x = 1.0f, .z = 0.0f}), std::numbers::pi, 1e-5);
}

TEST(Seats, OffersTheClosestFreeOne) {
  const std::vector<Seat> seats = {{.id = 1, .at = {.x = 0.0f}},
                                   {.id = 2, .at = {.x = 1.0f}},
                                   {.id = 3, .at = {.x = 1.1f}, .storey = 1}};
  EXPECT_EQ(NearestSeat(seats, {.x = 0.9f}, 0, 1.5f)->id, 2u);
  EXPECT_EQ(NearestSeat(seats, {.x = 0.9f}, 0, 1.5f, {2})->id, 1u);
  EXPECT_EQ(NearestSeat(seats, {.x = 9.0f}, 0, 1.5f), nullptr);
  EXPECT_EQ(SeatAt(seats, {.x = 1.05f}, 1), 3u);
  EXPECT_EQ(SeatAt(seats, {.x = 0.5f}, 0), 0u);
}

}  // namespace
}  // namespace nanommo
