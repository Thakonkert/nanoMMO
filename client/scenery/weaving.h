#ifndef NANOMMO_CLIENT_SCENERY_WEAVING_H_
#define NANOMMO_CLIENT_SCENERY_WEAVING_H_

#include <vector>

#include <raylib.h>

#include "client/render/triangles.h"
#include "client/scenery/joinery.h"
#include "client/scenery/wares.h"

namespace nanommo {

/// A loom with a cloth in the making, whose warp runs from the beam at the wall
/// to the one at the seat.
void AddLoom(const WallSpot& spot, std::vector<Face>& faces,
             const PieceSize& size, Color wood, Color cloth);

/// A spinning wheel, turned along the wall.
void AddSpinningWheel(const WallSpot& spot, std::vector<Face>& faces,
                      const PieceSize& size, Color wood, Color wool);

/// A roll of cloth that lies along the wall.
void AddClothRoll(const WallSpot& spot, std::vector<Face>& faces, float half,
                  float radius, Color cloth);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SCENERY_WEAVING_H_
