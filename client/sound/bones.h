#ifndef NANOMMO_CLIENT_SOUND_BONES_H_
#define NANOMMO_CLIENT_SOUND_BONES_H_

#include <cstdint>

#include "client/sound/synth.h"

namespace nanommo {

/// `clacks` knocks of bone on bone closer than a tenth of a second apart, as
/// teeth chatter. The first is the hardest, at sample 0. The peak is about 1.
///
///   |#  |#   |#    |:     |.
///   0   25   55    90     130 ms
Samples Clatter(Noise& noise, int clacks);

/// Loose joints on a step, 3 to 5 light clacks within about 0.12 s.
Samples Rattle(Noise& noise);

struct Remains {
  /// Meters.
  float height = 1.8f;
  /// Seconds until the body is down.
  float down = 1.4f;
};

/// A skeleton that falls apart, up to 1 s longer than `down`.
///
///   0             gives way, a Clatter
///   0.2 s - down  loose pieces land and the joints knock, closer and closer
///   down          the body lands, with the most clacks
///   from there    each bone bounces lower and sooner, until all lie still
Samples Crumble(const Remains& remains, uint32_t seed);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SOUND_BONES_H_
