#include "tools/bot/seat_search.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>

#include "common/content/seats.h"
#include "common/content/skills.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

uint32_t SeatUnder(const std::vector<Seat>& seats,
                   const SeatSearch::Emotes& emotes,
                   const protocol::Player& player) {
  return SitsOnSeat(emotes, player.emote())
             ? SeatAt(seats, {.x = player.drawn_x(), .z = player.drawn_z()},
                      player.storey())
             : 0;
}

const Seat* SeatSearch::Next(const std::vector<Seat>& seats,
                             const Emotes& emotes, const Players& players,
                             uint32_t them, uint32_t you, uint32_t number,
                             Clock::time_point now) {
  const auto leader = players.find(them);
  const uint32_t theirs =
      leader != players.end() ? SeatUnder(seats, emotes, leader->second) : 0;
  if (theirs == 0) {
    wanted_ = 0;
    given_up_.clear();
    return nullptr;
  }
  std::set<uint32_t> taken;
  for (const auto& [id, player] : players) {
    const uint32_t seat = SeatUnder(seats, emotes, player);
    if (id == you && seat != 0) {
      return &seats[seat - 1];
    }
    taken.insert(seat);
  }
  if (wanted_ != 0 && now - since_ > kPatience) {
    given_up_.insert(wanted_);
  }
  const Seat& middle = seats[theirs - 1];
  const auto away = [&middle](const Seat* seat) {
    return std::hypot(seat->at.x - middle.at.x, seat->at.z - middle.at.z);
  };
  std::vector<const Seat*> around;
  for (const Seat& seat : seats) {
    if (seat.id != theirs && seat.storey == middle.storey &&
        away(&seat) <= kRoom) {
      around.push_back(&seat);
    }
  }
  std::ranges::stable_sort(around, {}, away);
  for (std::size_t k = 0; k < around.size(); ++k) {
    const Seat* seat = around[(number + k) % around.size()];
    if (!taken.contains(seat->id) && !given_up_.contains(seat->id)) {
      if (seat->id != wanted_) {
        wanted_ = seat->id;
        since_ = now;
      }
      return seat;
    }
  }
  return nullptr;
}

}  // namespace nanommo
