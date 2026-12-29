#include "client/sound/water.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "client/sound/synth.h"

namespace nanommo {

namespace {

Samples Silence(float seconds) {
  return Samples(static_cast<std::size_t>(SamplesIn(seconds)), 0.0f);
}

// Noise in a band whose level wanders between 1 - depth and 1, `rate` times a
// second.
struct Churn {
  float hertz;
  float gain;
  float depth;
  float rate;
};

void AddChurn(Samples& samples, Noise& noise, const Churn& churn) {
  constexpr float kWide = 0.6f;
  Filter filter;
  const float step = churn.rate / kRate;
  float from = noise.Uniform();
  float to = noise.Uniform();
  float along = 0.0f;
  for (float& sample : samples) {
    along += step;
    if (along >= 1.0f) {
      along -= 1.0f;
      from = to;
      to = noise.Uniform();
    }
    const float eased = along * along * (3.0f - 2.0f * along);
    const float level = 1.0f - churn.depth * std::lerp(from, to, eased);
    sample +=
        churn.gain * level * filter.Run(noise.Next(), churn.hertz, kWide).band;
  }
}

void SetLevel(Samples& samples, float rms) {
  double sum = 0.0;
  for (const float sample : samples) {
    sum += static_cast<double>(sample) * sample;
  }
  const double was = std::sqrt(sum / static_cast<double>(samples.size()));
  for (float& sample : samples) {
    sample *= static_cast<float>(rms / was);
  }
}

}  // namespace

void AddSplashes(Samples& samples, Noise& noise, const Splashes& splashes,
                 float gain) {
  constexpr float kWide = 1.0f;
  // Uniform noise has an RMS of 1/sqrt(3), and the filter passes a band of
  // about pi/2 * hertz of the kRate/2.
  constexpr float kNoise = 1.732f;
  const float seconds = static_cast<float>(samples.size()) / kRate;
  const int count = static_cast<int>(splashes.per_second * seconds);
  for (int i = 0; i < count; ++i) {
    const auto start =
        static_cast<std::size_t>(noise.Uniform() * samples.size());
    const float hertz =
        splashes.low * std::pow(splashes.high / splashes.low, noise.Uniform());
    const float decay = splashes.periods / hertz;
    const float level = gain * std::pow(noise.Uniform(), splashes.skew) *
                        kNoise * std::sqrt(kRate / (3.14f * hertz));
    const auto length = static_cast<std::size_t>(SamplesIn(5.0f * decay));
    const float attack = 0.25f * decay;
    Filter filter;
    for (std::size_t s = 0; s < length && start + s < samples.size(); ++s) {
      const float t = static_cast<float>(s) / kRate;
      samples[start + s] += level * Envelope(t, attack, decay) *
                            filter.Run(noise.Next(), hertz, kWide).band;
    }
  }
}

Samples FountainWater(uint32_t seed, float seconds) {
  constexpr std::array<Churn, 4> kSheets = {{
      {.hertz = 260.0f, .gain = 0.55f, .depth = 0.5f, .rate = 5.0f},
      {.hertz = 800.0f, .gain = 0.34f, .depth = 0.45f, .rate = 8.0f},
      {.hertz = 2300.0f, .gain = 0.17f, .depth = 0.4f, .rate = 11.0f},
      {.hertz = 5600.0f, .gain = 0.07f, .depth = 0.35f, .rate = 13.0f},
  }};
  Noise noise(seed);
  Samples samples = Silence(seconds);
  for (const Churn& sheet : kSheets) {
    AddChurn(samples, noise, sheet);
  }
  AddSplashes(
      samples, noise,
      {.per_second = 170.0f, .low = 600.0f, .high = 4200.0f, .periods = 9.0f},
      0.3f);
  AddSplashes(
      samples, noise,
      {.per_second = 26.0f, .low = 220.0f, .high = 600.0f, .periods = 8.0f},
      0.4f);
  return samples;
}

Samples RainDrops(uint32_t seed, float seconds, float per_second, float rms) {
  Noise noise(seed);
  Samples samples = Silence(seconds);
  AddSplashes(samples, noise,
              {.per_second = per_second,
               .low = 700.0f,
               .high = 9000.0f,
               .periods = 7.0f},
              0.3f);
  // The bed is of the drops farther away, which merge.
  const float bed = std::sqrt(per_second / 420.0f);
  AddChurn(samples, noise,
           {.hertz = 650.0f, .gain = 0.3f * bed, .depth = 0.3f, .rate = 3.0f});
  AddChurn(
      samples, noise,
      {.hertz = 3800.0f, .gain = 0.08f * bed, .depth = 0.3f, .rate = 4.0f});
  SetLevel(samples, rms);
  return samples;
}

Samples RainOnWater(uint32_t seed, float seconds, float rms) {
  Noise noise(seed);
  Samples samples = Silence(seconds);
  AddSplashes(
      samples, noise,
      {.per_second = 190.0f, .low = 450.0f, .high = 2400.0f, .periods = 8.0f},
      0.3f);
  AddChurn(samples, noise,
           {.hertz = 900.0f, .gain = 0.12f, .depth = 0.4f, .rate = 4.0f});
  SetLevel(samples, rms);
  return samples;
}

}  // namespace nanommo
