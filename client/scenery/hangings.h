#ifndef NANOMMO_CLIENT_SCENERY_HANGINGS_H_
#define NANOMMO_CLIENT_SCENERY_HANGINGS_H_

#include <vector>

#include <raylib.h>

#include "client/scenery/carpentry.h"
#include "client/scenery/furniture.h"
#include "client/scenery/room_walls.h"
#include "common/terrain/house_rooms.h"

namespace nanommo {

/// Pictures, pans, pegs and what else fits the use of a room, on the parts of a
/// wall that neither a window nor a tall piece takes. `quarter` is the wall's,
/// as in Side.
void HangOnWall(Carpenter& carpenter, const HouseRoom& room, int quarter,
                const std::vector<WallOpening>& openings,
                const RoomStyle& style);

/// A rod over each window, and cloth to both sides of it.
void HangCurtains(Carpenter& carpenter, const HouseRoom& room, int quarter,
                  const std::vector<WallOpening>& openings,
                  const RoomStyle& style);

/// Herbs, onions and hams from the beam at `across`, of the rooms where someone
/// cooks or grows them.
void HangFromBeam(Carpenter& carpenter, const HouseRoom& room, float across,
                  float under, const RoomStyle& style);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SCENERY_HANGINGS_H_
