#ifndef NANOMMO_CLIENT_UI_BATTLE_BOARD_H_
#define NANOMMO_CLIENT_UI_BATTLE_BOARD_H_

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "client/platform/touch.h"
#include "common/content/content.h"
#include "common/content/dungeon.pb.h"
#include "common/content/world.pb.h"
#include "common/protocol/nanommo.pb.h"

namespace nanommo {

struct Rank {
  uint32_t faction = 0;
  uint32_t score = 0;
  uint32_t kills = 0;
  uint32_t towers = 0;
  /// Held now.
  uint32_t standards = 0;
  uint32_t waiting = 0;

  friend bool operator==(const Rank&, const Rank&) = default;
};

/// By descending score, ties by ascending id.
std::vector<Rank> Ranked(const protocol::Battle& battle,
                         const std::map<uint32_t, factions::Faction>& factions);

/// The factions under each other by rank, or beside each other on a phone.
/// `yours` is the faction of the player.
void DrawBattleBoard(const protocol::Battle& battle, const Content& content,
                     uint32_t yours, const Box& place, bool touch);

/// Score of a guild war with left seconds to go.
void DrawWarBoard(const protocol::Guild& yours, uint32_t left,
                  const Box& place);

/// Hours, minutes and seconds, as 00:18:42.
std::string HoursLeft(uint32_t seconds);

/// How far a stage of a dungeon is, as "2 / 4", or empty for a single step.
std::string ProgressOf(const dungeon::Stage& stage,
                       const protocol::Dungeon& dungeon);

/// The time left, and the goal of the current stage.
void DrawDungeonBoard(const protocol::Dungeon& dungeon, const world::Land& land,
                      const Box& place);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_UI_BATTLE_BOARD_H_
