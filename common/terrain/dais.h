#ifndef NANOMMO_COMMON_TERRAIN_DAIS_H_
#define NANOMMO_COMMON_TERRAIN_DAIS_H_

#include <array>

#include "common/terrain/place.h"
#include "common/terrain/storeys.h"

namespace nanommo {

/// See Dais in common/content/world.proto. Meters.
///
/// ```
///   seen from above            seen from the side
///
///        |=====|
///     o--+-----+--o              []        []
///     |           |              []        []   pillar_height
///   ==+     .     +==            []________[]
///   ==+           +==          _/|          |\_     rise
///     |           |           <-->    <----->
///     o--+-----+--o           run      half
///        |=====|  stairs
/// ```
struct Dais {
  static constexpr int kStorey = 1;

  Place middle;
  float half = 0.0f;
  float rise = 0.0f;
  float stairs = 0.0f;
  float run = 0.0f;
  float pillar = 0.0f;
  float pillar_height = 0.0f;

  bool empty() const { return half <= 0.0f; }
  /// From the middle to the foot of the stairs.
  float reach() const { return half + run; }
  /// The middles of the four pillars.
  std::array<Place, 4> Pillars() const;
};

/// `floor` is the height of the level ground around it.
StoreyPlan PlanOf(const Dais& dais, float floor);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_TERRAIN_DAIS_H_
