#include "client/sound/loot.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#include "client/sound/layers.h"
#include "client/sound/matter.h"

namespace nanommo {

namespace {

// Seconds. When the first piece lands.
constexpr float kLands = 0.02f;

// Peaks at which the three are about as loud to the ear, with the plain pat a
// little under the others.
constexpr float kOtherPeak = 0.7f;
constexpr float kVialPeak = 0.45f;
constexpr float kCoinsPeak = 0.5f;

// Leather that gives way under a small weight.
void AddPouch(Samples& mix, Noise& noise, float at, float gain) {
  const std::array<Band, 4> pat = {
      {{.hertz = noise.Between(130.0f, 170.0f),
        .level = 2.0f,
        .decay = 0.022f,
        .attack = 0.004f},
       {.hertz = noise.Between(320.0f, 420.0f),
        .level = 0.0f,
        .decay = 0.016f,
        .attack = 0.003f},
       {.hertz = 900.0f, .level = -9.0f, .decay = 0.014f, .attack = 0.004f},
       {.hertz = 2400.0f, .level = -19.0f, .decay = 0.02f, .attack = 0.008f}}};
  AddBurst(mix, noise, at, pat, gain);
}

void AddCoin(Samples& mix, Noise& noise, float at, float gain) {
  // Bending modes of a free disc, relative to the lowest.
  constexpr std::array<float, 5> kDisc = {1.0f, 1.73f, 2.33f, 3.91f, 4.11f};
  constexpr float kHighest = 17000.0f;
  const float lowest = noise.Between(5000.0f, 7600.0f);
  const float decay = 0.026f * noise.Between(0.6f, 1.2f);
  std::vector<Mode> modes;
  for (const float ratio : kDisc) {
    if (ratio * lowest > kHighest) {
      break;
    }
    // A struck relief splits each mode into a close pair.
    for (const float split : {1.0f, noise.Between(1.004f, 1.02f)}) {
      modes.push_back(
          {.hertz = ratio * lowest * split,
           .decay = decay * noise.Between(0.6f, 1.3f) / std::sqrt(ratio),
           .gain = noise.Between(0.35f, 1.0f) / ratio});
    }
  }
  AddModes(mix, at, ContactPulses(noise, 0.00007f, 2, 0.004f), modes, gain);
  constexpr std::array<Band, 2> kTick = {
      {{.hertz = 5200.0f, .level = -20.0f, .decay = 0.0018f},
       {.hertz = 9500.0f, .level = -21.0f, .decay = 0.0012f}}};
  AddBurst(mix, noise, at, kTick, gain);
}

Samples Coins(Noise& noise) {
  constexpr int kCoins = 9;
  constexpr float kOver = 0.2f;
  Samples ring;
  AddCoin(ring, noise, kLands, 1.0f);
  for (int coin = 1; coin < kCoins; ++coin) {
    // Uneven gaps that widen as the coins settle.
    const float share = (static_cast<float>(coin) - noise.Uniform()) /
                        static_cast<float>(kCoins);
    AddCoin(ring, noise, kLands + kOver * std::pow(share, 1.5f),
            noise.Between(0.25f, 0.85f) * (1.0f - 0.6f * share));
  }
  Normalize(ring, 0.7f);
  Samples pouch;
  AddPouch(pouch, noise, kLands, 1.0f);
  AddPouch(pouch, noise, kLands + 0.55f * kOver, 0.45f);
  Normalize(pouch, 0.4f);
  Mix(ring, pouch, 0.0f);
  return ring;
}

void AddGlass(Samples& mix, Noise& noise, float at, float lowest, float gain) {
  // Of a vial that its liquid damps.
  constexpr std::array<float, 6> kVial = {1.0f,  1.58f, 2.24f,
                                          2.92f, 3.75f, 4.6f};
  std::vector<Mode> modes;
  modes.reserve(kVial.size());
  for (const float ratio : kVial) {
    modes.push_back(
        {.hertz = lowest * ratio * noise.Between(0.985f, 1.015f),
         .decay = 0.026f * noise.Between(0.8f, 1.25f) / std::pow(ratio, 0.7f),
         .gain = noise.Between(0.5f, 1.0f) / std::pow(ratio, 0.6f)});
  }
  AddModes(mix, at, ContactPulses(noise, 0.00016f, 1, 0.0f), modes, gain);
  constexpr std::array<Band, 2> kTick = {
      {{.hertz = 1500.0f, .level = -22.0f, .decay = 0.004f},
       {.hertz = 6500.0f, .level = -24.0f, .decay = 0.0015f}}};
  AddBurst(mix, noise, at, kTick, gain);
}

Samples Vial(Noise& noise) {
  const float lowest = noise.Between(2300.0f, 2700.0f);
  Samples glass;
  AddGlass(glass, noise, kLands, lowest, 1.0f);
  AddGlass(glass, noise, kLands + noise.Between(0.055f, 0.08f), lowest, 0.45f);
  Normalize(glass, 0.55f);
  // Bubbles, which rise in pitch on the way up.
  constexpr int kBubbles = 4;
  Samples liquid;
  float at = kLands + 0.03f;
  for (int bubble = 0; bubble < kBubbles; ++bubble) {
    const float hertz = noise.Between(480.0f, 900.0f);
    Mix(liquid, Tone(0.09f, hertz, 1.45f * hertz, 0.006f, 0.022f), at,
        noise.Between(0.5f, 1.0f));
    at += noise.Between(0.03f, 0.06f);
  }
  Normalize(liquid, 0.2f);
  Mix(glass, liquid, 0.0f);
  Samples pouch;
  AddPouch(pouch, noise, kLands, 1.0f);
  Normalize(pouch, 0.4f);
  Mix(glass, pouch, 0.0f);
  return glass;
}

Samples Other(Noise& noise) {
  Samples pat;
  AddPouch(pat, noise, kLands, 1.0f);
  AddPouch(pat, noise, kLands + noise.Between(0.06f, 0.08f), 0.4f);
  // The rustle of the leather.
  AddGrains(pat, noise, 0.0f,
            {.count = 60,
             .over = 0.05f,
             .low = 1200.0f,
             .high = 4200.0f,
             .periods = 1.6f},
            0.05f);
  return pat;
}

}  // namespace

Loot LootOf(const ItemTable& items, uint32_t item) {
  if (item == 0) {
    return Loot::kCoins;
  }
  const auto found = items.by_id.find(item);
  return found != items.by_id.end() && found->second.look().has_flask()
             ? Loot::kVial
             : Loot::kOther;
}

Samples PickUp(Loot loot, uint32_t seed) {
  Noise noise(seed);
  Samples taken;
  float peak = 0.0f;
  switch (loot) {
    case Loot::kOther:
      taken = Other(noise);
      peak = kOtherPeak;
      break;
    case Loot::kVial:
      taken = Vial(noise);
      peak = kVialPeak;
      break;
    case Loot::kCoins:
      taken = Coins(noise);
      peak = kCoinsPeak;
      break;
  }
  FadeOut(taken);
  Normalize(taken, peak);
  return taken;
}

}  // namespace nanommo
