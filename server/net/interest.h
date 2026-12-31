#ifndef NANOMMO_SERVER_NET_INTEREST_H_
#define NANOMMO_SERVER_NET_INTEREST_H_

#include <cstdint>
#include <vector>

#include "server/world/cells.h"

namespace nanommo {

/// What the players of a cell are sent, by ids.
struct View {
  /// The players in the cell, who all get the rest.
  std::vector<uint32_t> here;
  std::vector<uint32_t> players;
  std::vector<uint32_t> monsters;
  std::vector<uint32_t> npcs;
};

/// A view for each cell that has players. `npcs` changes when one crosses into
/// another cell, and is kept between ticks by the caller.
class Views : public CellGrid<View> {
 public:
  template <typename PlayerUnits, typename MonsterUnits>
  void Fill(const PlayerUnits& players, const MonsterUnits& monsters,
            const Cells& npcs, const Cells& field = {}) {
    players_.Fill(players);
    monsters_.Fill(monsters);
    Look(npcs, field);
  }

 private:
  void Look(const Cells& npcs, const Cells& field);

  Cells players_;
  Cells monsters_;
};

}  // namespace nanommo

#endif  // NANOMMO_SERVER_NET_INTEREST_H_
