#include "client/sound/devices.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "gtest/gtest.h"

#include "client/sound/synth.h"

namespace nanommo {
namespace {

float LoudIn(const Samples& samples, float from, float to) {
  const int first = SamplesIn(from);
  const int last = SamplesIn(to);
  double sum = 0.0;
  for (int i = first; i < last; ++i) {
    sum += samples.at(i) * samples.at(i);
  }
  return std::sqrt(static_cast<float>(sum / (last - first)));
}

int Crossings(const Samples& samples, float from, float to) {
  int crossings = 0;
  for (int i = SamplesIn(from) + 1; i < SamplesIn(to); ++i) {
    crossings += (samples.at(i) > 0.0f) != (samples.at(i - 1) > 0.0f);
  }
  return crossings;
}

TEST(DeviceSounds, StayWithinTheRangeOfTheSpeaker) {
  for (uint32_t seed = 1; seed <= 3; ++seed) {
    for (const Samples& sound : {Portcullis(seed, 3.2f), Ignition(seed),
                                 Toll(seed, 0.6f), Toll(seed, 1.5f)}) {
      EXPECT_TRUE(std::ranges::all_of(
          sound, [](float sample) { return std::isfinite(sample); }));
      EXPECT_LE(Peak(sound), 1.0f);
      EXPECT_GT(Peak(sound), 0.5f);
      EXPECT_LT(std::abs(sound.back()), 0.001f);
    }
  }
}

TEST(DeviceSounds, PortcullisIsLoudestAsItStops) {
  const Samples gate = Portcullis(1, 3.2f);
  EXPECT_GT(LoudIn(gate, 3.2f, 3.3f), 2.0f * LoudIn(gate, 1.0f, 3.0f));
}

TEST(DeviceSounds, LargerBellsAreLower) {
  EXPECT_GT(Crossings(Toll(1, 0.6f), 0.5f, 1.0f),
            1.5f * Crossings(Toll(1, 1.5f), 0.5f, 1.0f));
}

}  // namespace
}  // namespace nanommo
