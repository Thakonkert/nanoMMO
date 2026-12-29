#ifndef NANOMMO_CLIENT_SCENERY_CROSSING_H_
#define NANOMMO_CLIENT_SCENERY_CROSSING_H_

#include <vector>

#include <raylib.h>

#include "client/render/camera.h"
#include "client/scenery/carpentry.h"
#include "client/scenery/flames.h"
#include "common/content/world.pb.h"
#include "common/terrain/terrain.h"

namespace nanommo {

/// Scenery of a land's crossing. Empty for a land without one.
struct CrossingScene {
  std::vector<Raised> pieces;
  /// Of the tapers and the ruin.
  std::vector<Flame> flames;
  /// Scenery that the follow camera stays in front of.
  std::vector<Bulk> bulks;
};

CrossingScene RaiseCrossing(const Terrain& terrain, const world::Land& own);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SCENERY_CROSSING_H_
