#include "server/world/seating.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/seats.h"
#include "common/content/world.h"
#include "common/terrain/coordinate.h"
#include "common/terrain/lands.h"
#include "common/terrain/terrain.h"
#include "server/world/world.h"

namespace {

using nanommo::Content;
using nanommo::Position;
using nanommo::Seat;
using nanommo::World;

constexpr std::chrono::milliseconds kTick(50);

class Seats : public testing::Test {
 protected:
  Seats()
      : content_(std::make_shared<const Content>(
            *nanommo::ReadContent(NANOMMO_CONTENT))),
        land_(nanommo::LandNamed("Candlemere")),
        world_(1,
               nanommo::Terrain(1 + nanommo::Lands()[land_].seed,
                                nanommo::ShapeOf(content_->world, land_)),
               content_),
        seats_(nanommo::SeatsOf(content_->world.lands(land_))) {}

  std::optional<Position> Beside(const Seat& seat) const {
    for (const float away : {0.6f, 0.8f, 1.0f, 1.3f}) {
      for (int k = 0; k < 16; ++k) {
        const float turn = 0.3927f * static_cast<float>(k);
        const Position at{.x = seat.at.x + away * std::sin(turn),
                          .z = seat.at.z + away * std::cos(turn),
                          .storey = seat.storey};
        if (world_.terrain().Walkable(at)) {
          return at;
        }
      }
    }
    return std::nullopt;
  }

  const Seat& FirstOf(nanommo::skills::Emote::Seated seated) const {
    for (const Seat& seat : seats_) {
      if (seat.seated == seated && Beside(seat)) {
        return seat;
      }
    }
    ADD_FAILURE() << "no seat";
    return seats_.front();
  }

  Position Join(uint32_t id, const Seat& seat) {
    const Position at = *Beside(seat);
    world_.Join(id, {.name = "alice",
                     .x = at.x,
                     .z = at.z,
                     .storey = at.storey,
                     .health = 100,
                     .land = land_});
    return at;
  }

  void Run(int ticks) {
    for (int k = 0; k < ticks; ++k) {
      world_.Step(kTick);
    }
  }

  const nanommo::Player& Player(uint32_t id) const {
    return world_.players().at(id);
  }

  std::shared_ptr<const Content> content_;
  int land_;
  World world_;
  std::vector<Seat> seats_;
};

TEST_F(Seats, APlayerSitsDownAndGetsUpWhereTheyStood) {
  const Seat& seat = FirstOf(nanommo::skills::Emote::TABLE);
  const Position from = Join(1, seat);
  ASSERT_TRUE(world_.seating().Sit(1, seat.id).ok());
  Run(20);
  EXPECT_NEAR(Player(1).x.metres(), seat.at.x, 0.01f);
  EXPECT_NEAR(Player(1).z.metres(), seat.at.z, 0.01f);
  EXPECT_NEAR(Player(1).height.metres(), seat.height, 0.01f);
  EXPECT_NEAR(Player(1).yaw, seat.yaw, 0.001f);
  EXPECT_TRUE(nanommo::Sits(content_->emotes, Player(1).emote));
  EXPECT_EQ(FeetOf(Player(1)), from);

  world_.SetInput(1, 1.0f, 0.0f, false);
  Run(1);
  EXPECT_EQ(Player(1).emote, 0u);
  world_.SetInput(1, 0.0f, 0.0f, false);
  Run(20);
  EXPECT_EQ(Player(1).sitting.seat, 0u);
  EXPECT_NEAR(Player(1).x.metres(), from.x.metres(), 0.01f);
  EXPECT_NEAR(Player(1).z.metres(), from.z.metres(), 0.01f);
  EXPECT_EQ(Player(1).height, nanommo::Coordinate());
}

TEST_F(Seats, RefusesATakenOneOneOutOfReachAndAnUnknownOne) {
  const Seat& seat = FirstOf(nanommo::skills::Emote::TABLE);
  Join(1, seat);
  Join(2, seat);
  ASSERT_TRUE(world_.seating().Sit(1, seat.id).ok());
  EXPECT_FALSE(world_.seating().Sit(2, seat.id).ok());
  EXPECT_FALSE(world_.seating().Sit(2, 100000).ok());
  const Seat& far = FirstOf(nanommo::skills::Emote::ARMS);
  EXPECT_FALSE(world_.seating().Sit(2, far.id).ok());

  world_.Leave(1);
  EXPECT_TRUE(world_.seating().Sit(2, seat.id).ok());
}

TEST_F(Seats, AJumpGetsUpWithoutAJump) {
  const Seat& seat = FirstOf(nanommo::skills::Emote::BENCH);
  Join(1, seat);
  world_.SetInput(1, 0.0f, 0.0f, false);
  ASSERT_TRUE(world_.seating().Sit(1, seat.id).ok());
  Run(20);
  world_.SetInput(1, 0.0f, 0.0f, false, false, 0.0f, 1, true);
  Run(1);
  EXPECT_TRUE(Player(1).sitting.rises);
  Run(15);
  EXPECT_EQ(Player(1).sitting.seat, 0u);
  EXPECT_EQ(Player(1).height, nanommo::Coordinate());
}

TEST_F(Seats, OfTheGreatHallHoldDozens) {
  std::set<uint32_t> reached;
  for (const Seat& seat : seats_) {
    if (seat.seated == nanommo::skills::Emote::TABLE && seat.storey == 0 &&
        Beside(seat)) {
      reached.insert(seat.id);
    }
  }
  EXPECT_GT(reached.size(), 100u);
}

}  // namespace
