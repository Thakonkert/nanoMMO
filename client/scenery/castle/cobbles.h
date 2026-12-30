#ifndef NANOMMO_CLIENT_SCENERY_CASTLE_COBBLES_H_
#define NANOMMO_CLIENT_SCENERY_CASTLE_COBBLES_H_

#include <array>
#include <span>

#include <raylib.h>

#include "client/scenery/castle/model.h"
#include "client/scenery/castle/parts.h"
#include "client/scenery/paving.h"
#include "common/content/world.pb.h"

namespace nanommo {

/// In meters, from the tops of the cobbles down to the mortar between them.
inline constexpr float kBedUnder = 0.055f;

/// A piece of ground under cobbles, as high as their tops, in the tint that
/// it has from afar.
struct Slab {
  std::array<Vector3, 4> corners;
  std::array<Color, 4> tints;
};

/// In the colors of a castle's floors and mortar, without lanes or squares.
world::Paving PavingOf(const Quarry& quarry, float cobble);

/// The cobbles of a town in parts of kPatch meters. Up close the slabs are the
/// mortar under them, and from afar they're flagstones in their place.
void AddCobbles(CastleModel& model, const CobbleBed& bed,
                const world::Paving& paving, std::span<const Slab> slabs,
                bool inside);
/// The cobbles alone, for a bed that is drawn with them.
void AddCobbles(Masonry& masonry, const CobbleBed& bed,
                const world::Paving& paving);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SCENERY_CASTLE_COBBLES_H_
