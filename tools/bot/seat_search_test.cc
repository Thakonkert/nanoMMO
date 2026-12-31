#include "tools/bot/seat_search.h"

#include <chrono>
#include <cstdint>
#include <set>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/seats.h"
#include "common/content/skills.pb.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {
namespace {

constexpr uint32_t kThem = 1;
constexpr uint32_t kYou = 2;
constexpr uint32_t kPose = 7;

std::vector<Seat> RowOf(uint32_t count) {
  std::vector<Seat> seats;
  for (uint32_t k = 0; k < count; ++k) {
    seats.push_back({.id = k + 1, .at = {.x = static_cast<float>(k)}});
  }
  return seats;
}

SeatSearch::Emotes Poses() {
  SeatSearch::Emotes emotes;
  emotes[kPose].set_ending(skills::Emote::HOLD);
  emotes[kPose].set_seated(skills::Emote::BENCH);
  return emotes;
}

protocol::Player At(float x, bool sits) {
  protocol::Player player;
  player.set_drawn_x(x);
  player.set_emote(sits ? kPose : 0);
  return player;
}

TEST(SeatSearch, WaitsUntilThePlayerSits) {
  const std::vector<Seat> seats = RowOf(4);
  SeatSearch search;
  SeatSearch::Players players = {{kThem, At(0.0f, false)},
                                 {kYou, At(9.0f, false)}};
  const auto now = SeatSearch::Clock::now();
  EXPECT_EQ(search.Next(seats, Poses(), players, kThem, kYou, 0, now), nullptr);
  players[kThem] = At(0.0f, true);
  ASSERT_NE(search.Next(seats, Poses(), players, kThem, kYou, 0, now), nullptr);
  players[kThem] = At(0.0f, false);
  EXPECT_EQ(search.Next(seats, Poses(), players, kThem, kYou, 0, now), nullptr);
}

TEST(SeatSearch, SpreadsTheBotsOverTheSeats) {
  const std::vector<Seat> seats = RowOf(12);
  const SeatSearch::Players players = {{kThem, At(5.0f, true)},
                                       {kYou, At(9.0f, false)}};
  const auto now = SeatSearch::Clock::now();
  std::set<uint32_t> chosen;
  for (uint32_t number = 20; number < 31; ++number) {
    SeatSearch search;
    const Seat* seat =
        search.Next(seats, Poses(), players, kThem, kYou, number, now);
    ASSERT_NE(seat, nullptr);
    chosen.insert(seat->id);
  }
  EXPECT_EQ(chosen.size(), 11u);
  EXPECT_FALSE(chosen.contains(6));
}

TEST(SeatSearch, GoesOnToTheNextOfATakenOrFarOne) {
  const std::vector<Seat> seats = RowOf(4);
  SeatSearch search;
  SeatSearch::Players players = {{kThem, At(0.0f, true)},
                                 {kYou, At(9.0f, false)}};
  const auto now = SeatSearch::Clock::now();
  const auto next = [&](SeatSearch::Clock::time_point when) {
    const Seat* seat =
        search.Next(seats, Poses(), players, kThem, kYou, 0, when);
    return seat != nullptr ? seat->id : 0;
  };
  EXPECT_EQ(next(now), 2u);
  players[3] = At(1.0f, true);
  EXPECT_EQ(next(now), 3u);
  EXPECT_EQ(next(now + SeatSearch::kPatience), 3u);
  EXPECT_EQ(next(now + SeatSearch::kPatience + std::chrono::seconds(1)), 4u);
  players[4] = At(3.0f, true);
  EXPECT_EQ(next(now + SeatSearch::kPatience + std::chrono::seconds(1)), 0u);
}

TEST(SeatSearch, StaysOnItsSeat) {
  const std::vector<Seat> seats = RowOf(4);
  SeatSearch search;
  const SeatSearch::Players players = {{kThem, At(0.0f, true)},
                                       {kYou, At(3.0f, true)}};
  const Seat* seat = search.Next(seats, Poses(), players, kThem, kYou, 0,
                                 SeatSearch::Clock::now());
  ASSERT_NE(seat, nullptr);
  EXPECT_EQ(seat->id, 4u);
}

}  // namespace
}  // namespace nanommo
