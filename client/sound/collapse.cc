#include "client/sound/collapse.h"

#include <array>
#include <cmath>
#include <cstddef>

#include "client/sound/boom.h"
#include "client/sound/layers.h"
#include "client/sound/matter.h"
#include "client/sound/quake.h"

namespace nanommo {

namespace {

struct Layer {
  float hertz;
  /// Decibels.
  float level;
};

constexpr std::array<Layer, 5> kGrind = {{
    {.hertz = 70.0f, .level = 0.0f},
    {.hertz = 150.0f, .level = 0.0f},
    {.hertz = 320.0f, .level = -3.0f},
    {.hertz = 750.0f, .level = -8.0f},
    {.hertz = 1800.0f, .level = -13.0f},
}};

// Stone on stone, louder until `lands` and gone 0.2 s after it.
Samples Grind(Noise& noise, float lands) {
  Samples grind;
  for (const Layer& layer : kGrind) {
    Mix(grind,
        Hiss(noise, lands + 0.2f, layer.hertz, 0.8f, Pass::kBand, 0.05f,
             100.0f),
        0.0f, Level(layer.level));
  }
  for (std::size_t i = 0; i < grind.size(); ++i) {
    const float share = Seconds(i) / lands;
    grind[i] *= share < 1.0f ? 0.25f + 0.75f * share * share
                             : std::exp(-(share - 1.0f) * lands / 0.05f);
  }
  // Lumps, and the grain of the stone.
  Roughen(grind, noise, 13.0f, 0.25f);
  Roughen(grind, noise, 70.0f, 0.4f);
  Normalize(grind, 1.0f);
  return grind;
}

void AddStone(Samples& mix, Noise& noise, float at, float gain) {
  Mix(mix,
      Boom(noise, {.length = noise.Between(0.6f, 1.2f),
                   .crack = noise.Between(0.3f, 0.7f)}),
      at, gain * noise.Between(0.6f, 1.0f));
}

}  // namespace

Samples Collapse(uint32_t seed, float lands) {
  Noise noise(seed);
  Samples mix;
  Mix(mix, Quake(noise), 0.0f, 0.4f);
  Mix(mix, Grind(noise, lands), 0.0f, 0.75f);
  constexpr int kBefore = 7;
  for (int i = 1; i <= kBefore; ++i) {
    const float share = static_cast<float>(i) / (kBefore + 1);
    AddStone(mix, noise,
             lands * std::sqrt(share) + noise.Between(-0.03f, 0.03f),
             0.12f + 0.2f * share);
  }
  Mix(mix, Quake(noise), lands, 1.0f);
  constexpr int kAfter = 9;
  for (int i = 1; i <= kAfter; ++i) {
    const float share = static_cast<float>(i) / kAfter;
    AddStone(
        mix, noise,
        lands + 0.15f + 1.6f * share * share + noise.Between(-0.03f, 0.03f),
        0.45f * std::pow(1.0f - 0.8f * share, 1.5f));
  }
  Mix(mix, Debris(noise, 1.4f, 160), lands + 0.05f, 0.35f);
  Samples roll = Hiss(noise, 3.0f, 190.0f, 0.7f, Pass::kLow, 0.05f, 0.65f);
  Roughen(roll, noise, 8.0f, 0.3f);
  Mix(mix, roll, lands, 1.6f);
  Saturate(mix, 1.3f);
  Normalize(mix, 0.95f);
  FadeOut(mix);
  return mix;
}

}  // namespace nanommo
