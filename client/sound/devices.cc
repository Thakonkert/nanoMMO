#include "client/sound/devices.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "client/sound/layers.h"
#include "client/sound/matter.h"
#include "client/sound/quake.h"

namespace nanommo {

namespace {

constexpr std::array<Band, 4> kLink = {{
    {.hertz = 420.0f, .level = -10.0f, .decay = 0.02f},
    {.hertz = 1300.0f, .level = -3.0f, .decay = 0.022f},
    {.hertz = 2900.0f, .level = -2.0f, .decay = 0.03f},
    {.hertz = 5600.0f, .level = -9.0f, .decay = 0.02f},
}};

constexpr std::array<Band, 4> kStop = {{
    {.hertz = 75.0f, .level = 3.0f, .decay = 0.11f},
    {.hertz = 260.0f, .level = 0.0f, .decay = 0.05f},
    {.hertz = 900.0f, .level = -5.0f, .decay = 0.05f},
    {.hertz = 2400.0f, .level = -8.0f, .decay = 0.06f},
}};

}  // namespace

Samples Portcullis(uint32_t seed, float seconds) {
  Noise noise(seed);
  Samples mix;
  Samples scrape =
      Hiss(noise, seconds, 520.0f, 1.1f, Pass::kBand, 0.25f, 100.0f);
  Mix(scrape, Hiss(noise, seconds, 1700.0f, 1.4f, Pass::kBand, 0.25f, 100.0f),
      0.0f, 0.4f);
  Mix(scrape, Hiss(noise, seconds, 110.0f, 0.8f, Pass::kLow, 0.2f, 100.0f),
      0.0f, 0.9f);
  Roughen(scrape, noise, 24.0f, 0.2f);
  Roughen(scrape, noise, 6.0f, 0.35f);
  Normalize(scrape, 1.0f);
  Mix(mix, scrape, 0.0f, 0.3f);
  constexpr float kLinks = 6.0f;
  float at = 0.08f;
  while (at < seconds - 0.1f) {
    AddBurst(mix, noise, at, kLink, noise.Between(0.22f, 0.5f));
    at += noise.Between(0.8f, 1.2f) / kLinks;
  }
  AddBurst(mix, noise, seconds, kStop, 1.0f);
  AddBurst(mix, noise, seconds + 0.09f, kLink, 0.4f);
  Mix(mix, Debris(noise, 0.6f, 40), seconds + 0.03f, 0.2f);
  Saturate(mix, 1.2f);
  Normalize(mix, 0.9f);
  FadeOut(mix);
  return mix;
}

Samples Ignition(uint32_t seed) {
  Noise noise(seed);
  Samples mix = Whoosh(noise, 0.7f, 180.0f, 900.0f, 0.4f);
  Normalize(mix, 0.8f);
  Mix(mix, Hiss(noise, 1.5f, 240.0f, 0.7f, Pass::kLow, 0.12f, 0.45f), 0.0f,
      0.9f);
  Mix(mix, Crackle(noise, 1.4f, 26.0f, 1900.0f, 2.0f, 0.1f, 0.6f), 0.1f, 0.4f);
  Normalize(mix, 0.85f);
  FadeOut(mix);
  return mix;
}

Samples Toll(uint32_t seed, float size) {
  Noise noise(seed);
  // Of the strike note, with the time constants of a bell 1 m high.
  constexpr std::array<Mode, 9> kPartials = {{
      {.hertz = 0.5f, .decay = 1.7f, .gain = 0.55f},
      {.hertz = 1.0f, .decay = 1.1f, .gain = 0.75f},
      {.hertz = 1.19f, .decay = 0.95f, .gain = 0.8f},
      {.hertz = 1.5f, .decay = 0.55f, .gain = 0.35f},
      {.hertz = 2.0f, .decay = 0.6f, .gain = 0.7f},
      {.hertz = 2.52f, .decay = 0.32f, .gain = 0.35f},
      {.hertz = 3.01f, .decay = 0.26f, .gain = 0.35f},
      {.hertz = 4.17f, .decay = 0.16f, .gain = 0.3f},
      {.hertz = 5.43f, .decay = 0.1f, .gain = 0.22f},
  }};
  const float pitch = 330.0f / std::max(size, 0.2f);
  std::vector<Mode> modes;
  for (const Mode& partial : kPartials) {
    // Two close modes each, since a cast bell isn't quite round.
    for (const float off : {1.0f, 1.0f + noise.Between(0.0015f, 0.004f)}) {
      modes.push_back({.hertz = pitch * partial.hertz * off,
                       .decay = partial.decay * std::sqrt(size),
                       .gain = 0.5f * partial.gain});
    }
  }
  Samples mix(static_cast<std::size_t>(SamplesIn(4.5f)), 0.0f);
  AddModes(mix, 0.0f, ContactPulses(noise, 0.0011f, 1, 0.002f), modes, 1.0f);
  Normalize(mix, 0.8f);
  constexpr std::array<Band, 2> kClapper = {{
      {.hertz = 700.0f, .level = -4.0f, .decay = 0.012f},
      {.hertz = 2600.0f, .level = -6.0f, .decay = 0.009f},
  }};
  AddBurst(mix, noise, 0.0f, kClapper, 0.35f);
  Normalize(mix, 0.9f);
  FadeOut(mix);
  return mix;
}

}  // namespace nanommo
