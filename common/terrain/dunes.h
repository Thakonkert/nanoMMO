#ifndef NANOMMO_COMMON_TERRAIN_DUNES_H_
#define NANOMMO_COMMON_TERRAIN_DUNES_H_

#include <cstdint>

#include "common/terrain/place.h"

namespace nanommo {

/// See Dunes in common/content/world.proto. Height 0 for none.
struct Dunes {
  float height = 0.0f;
  float apart = 36.0f;
  /// Fraction of a full turn from east.
  float turn = 0.0f;
};

/// Over the ground between the rows, for a land's seed.
///
/// ```
///                .-'|  crest
///   wind ->  .-'    |
///        .-'         \  slip face
///    _.-'             \_ the next row
///    |<- kWindward ->|<->| lee
/// ```
float DuneHeight(uint32_t seed, const Dunes& dunes, LocalPlace at);

}  // namespace nanommo

#endif  // NANOMMO_COMMON_TERRAIN_DUNES_H_
