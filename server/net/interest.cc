#include "server/net/interest.h"

namespace nanommo {

void Views::Look(const Cells& npcs, const Cells& field) {
  clear();
  for (const auto& [cell, here] : players_) {
    View& view = (*this)[cell];
    view.here = here;
    view.players.clear();
    view.monsters.clear();
    view.npcs.clear();
    for (int dz = -kInterestCells; dz <= kInterestCells; ++dz) {
      for (int dx = -kInterestCells; dx <= kInterestCells; ++dx) {
        const Cell near{.x = cell.x + dx, .z = cell.z + dz};
        players_.Collect(near, view.players);
        monsters_.Collect(near, view.monsters);
        field.Collect(near, view.monsters);
        npcs.Collect(near, view.npcs);
      }
    }
  }
}

}  // namespace nanommo
