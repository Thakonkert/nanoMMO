#ifndef NANOMMO_CLIENT_SOUND_WATER_H_
#define NANOMMO_CLIENT_SOUND_WATER_H_

#include <cstdint>

#include "client/sound/synth.h"

namespace nanommo {

/// Bursts of noise at random times, each in a band about an octave wide. A
/// sine in their place is heard as a note.
struct Splashes {
  float per_second;
  /// Hertz, log-uniform.
  float low;
  float high;
  /// Periods until a splash has decayed by 1/e, which gives low ones longer.
  float periods;
  /// Amplitudes are u^skew, u uniform in [0, 1].
  float skew = 2.0f;
};

/// Over all of the samples. gain is for the RMS of the loudest splash.
void AddSplashes(Samples& samples, Noise& noise, const Splashes& splashes,
                 float gain);

/// Falling water without a start or an end, for a loop of `seconds`.
Samples FountainWater(uint32_t seed, float seconds);

/// Rain on the ground and leaves. rms is the level of the whole.
Samples RainDrops(uint32_t seed, float seconds, float per_second, float rms);

/// Rain on the sea and rivers, duller than RainDrops().
Samples RainOnWater(uint32_t seed, float seconds, float rms);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SOUND_WATER_H_
