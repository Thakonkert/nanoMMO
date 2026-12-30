#ifndef NANOMMO_CLIENT_SCENERY_CASTLE_WORN_FLOOR_H_
#define NANOMMO_CLIENT_SCENERY_CASTLE_WORN_FLOOR_H_

#include <cstdint>
#include <functional>

#include <raylib.h>

#include "client/scenery/castle/parts.h"

namespace nanommo {

/// A level floor between the inner faces of a room's walls, in meters.
struct WornFloor {
  Rectangle room{};
  /// Of the tops of the flags, over the sea.
  float height = 0.0f;
  /// Whether nothing is built on a place.
  std::function<bool(float x, float z)> open;
  /// Whether a carpet lies there, which the flags stay under.
  std::function<bool(float x, float z)> carpet;
};

/// Flags in slightly bent rows with wide joints, on a bed of dirt. Gravel lies
/// where flags are gone, and broken slabs lie along the walls.
void AddWornFloor(Works& works, const Quarry& quarry, const WornFloor& floor,
                  uint32_t seed);

/// Whether a place has gravel in place of flags, which is more often so along
/// the walls. `from_wall` is in meters.
bool FlagsGone(float x, float z, float from_wall);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SCENERY_CASTLE_WORN_FLOOR_H_
