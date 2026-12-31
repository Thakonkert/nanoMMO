#ifndef NANOMMO_COMMON_CONTENT_FURNITURE_H_
#define NANOMMO_COMMON_CONTENT_FURNITURE_H_

#include <cstdint>
#include <vector>

#include "common/content/world.pb.h"
#include "common/terrain/house_rooms.h"

namespace nanommo {

/// Furniture for the size and the door of a room. A house without a trade is a
/// home, one of several by its quirks. The server and the clients place it
/// alike, since bodies walk around it.
///
/// ```
///   +--------------------+
///   | shelf  chest shelf |   back
///   | bed   +------+     |
///   |  far  | free | near|   `far` is the side away from the door
///   |       +-+  +-+     |
///   | table   |  |       |
///   +---------+--+-------+
/// ```
std::vector<Furniture> FurnitureOf(const HouseRoom& room, world::Trade trade,
                                   uint32_t quirks);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_CONTENT_FURNITURE_H_
