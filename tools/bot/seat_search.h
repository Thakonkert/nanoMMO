#ifndef NANOMMO_TOOLS_BOT_SEAT_SEARCH_H_
#define NANOMMO_TOOLS_BOT_SEAT_SEARCH_H_

#include <chrono>
#include <cstdint>
#include <map>
#include <set>
#include <vector>

#include "common/content/seats.h"
#include "common/content/skills.pb.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

/// Seats the bots around a player who sits on a bench, a chair or a throne.
///
/// ```
///   seats within kRoom of the player, by distance    1 2 3 4 5 6 7 ...
///   bot n begins at n modulo their number                  ^
///   a seat that is taken, or not reached in kPatience      -> the next one
/// ```
class SeatSearch {
 public:
  using Clock = std::chrono::steady_clock;
  using Emotes = std::map<uint32_t, skills::Emote>;
  using Players = std::map<uint32_t, protocol::Player>;

  /// Meters around the followed player.
  static constexpr float kRoom = 16.0f;
  static constexpr auto kPatience = std::chrono::seconds(15);

  /// The one to walk to or to stay on. nullptr while the player stands, and
  /// for a bot that is left without a seat.
  const Seat* Next(const std::vector<Seat>& seats, const Emotes& emotes,
                   const Players& players, uint32_t them, uint32_t you,
                   uint32_t number, Clock::time_point now);

 private:
  /// Id of the seat that the bot is on the way to, or 0.
  uint32_t wanted_ = 0;
  Clock::time_point since_;
  std::set<uint32_t> given_up_;
};

/// The seat that the player sits on, or 0.
uint32_t SeatUnder(const std::vector<Seat>& seats,
                   const SeatSearch::Emotes& emotes,
                   const protocol::Player& player);

}  // namespace nanommo

#endif  // NANOMMO_TOOLS_BOT_SEAT_SEARCH_H_
