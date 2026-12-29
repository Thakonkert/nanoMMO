#include "client/sound/water.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "gtest/gtest.h"

#include "client/sound/synth.h"

namespace {

using nanommo::Samples;

constexpr float kSeconds = 4.0f;

float Repeats(const Samples& samples, std::size_t from) {
  constexpr std::size_t kWindow = 1024;
  constexpr std::size_t kShortest = 12;
  constexpr std::size_t kLongest = 200;
  float most = 0.0f;
  for (std::size_t lag = kShortest; lag < kLongest; ++lag) {
    double both = 0.0;
    double early = 1e-12;
    double late = 1e-12;
    for (std::size_t i = from; i + lag < from + kWindow; ++i) {
      both += static_cast<double>(samples[i]) * samples[i + lag];
      early += static_cast<double>(samples[i]) * samples[i];
      late += static_cast<double>(samples[i + lag]) * samples[i + lag];
    }
    most = std::max(most, static_cast<float>(both / std::sqrt(early * late)));
  }
  return most;
}

float Pitch(const Samples& samples) {
  std::vector<float> windows;
  for (std::size_t from = 0; from + 1024 < samples.size(); from += 4096) {
    windows.push_back(Repeats(samples, from));
  }
  std::ranges::nth_element(windows, windows.begin() + windows.size() / 2);
  return windows[windows.size() / 2];
}

float Rms(const Samples& samples) {
  double sum = 0.0;
  for (const float sample : samples) {
    sum += static_cast<double>(sample) * sample;
  }
  return static_cast<float>(std::sqrt(sum / samples.size()));
}

TEST(Water, HasNoPitch) {
  Samples sine(static_cast<std::size_t>(nanommo::SamplesIn(kSeconds)));
  nanommo::Oscillator oscillator;
  for (float& sample : sine) {
    sample = oscillator.Next(900.0f);
  }
  EXPECT_GT(Pitch(sine), 0.9f);
  for (const uint32_t seed : {1u, 2u}) {
    EXPECT_LT(Pitch(nanommo::FountainWater(seed, kSeconds)), 0.27f);
    EXPECT_LT(Pitch(nanommo::RainDrops(seed, kSeconds, 420.0f, 0.07f)), 0.27f);
    EXPECT_LT(Pitch(nanommo::RainDrops(seed, kSeconds, 1800.0f, 0.1f)), 0.27f);
    EXPECT_LT(Pitch(nanommo::RainOnWater(seed, kSeconds, 0.06f)), 0.27f);
  }
}

TEST(Water, RainsAtTheLevelItIsGiven) {
  EXPECT_NEAR(Rms(nanommo::RainDrops(1, kSeconds, 420.0f, 0.07f)), 0.07f,
              0.001f);
  EXPECT_NEAR(Rms(nanommo::RainOnWater(1, kSeconds, 0.05f)), 0.05f, 0.001f);
}

TEST(Water, GoesOnWithoutAGap) {
  const Samples fountain = nanommo::FountainWater(1, kSeconds);
  const float whole = Rms(fountain);
  const auto step = static_cast<std::size_t>(nanommo::SamplesIn(0.1f));
  for (std::size_t from = 0; from + step <= fountain.size(); from += step) {
    const Samples part(fountain.begin() + from, fountain.begin() + from + step);
    EXPECT_GT(Rms(part), 0.5f * whole) << from;
    EXPECT_LT(Rms(part), 2.0f * whole) << from;
  }
}

}  // namespace
