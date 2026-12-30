#include "client/sound/bones.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "gtest/gtest.h"

#include "client/sound/synth.h"

namespace {

using nanommo::Clatter;
using nanommo::Crumble;
using nanommo::Noise;
using nanommo::Rattle;
using nanommo::Remains;
using nanommo::Samples;

constexpr uint32_t kSeeds = 12;

bool Finite(const Samples& samples) {
  return std::ranges::all_of(
      samples, [](float sample) { return std::isfinite(sample); });
}

float LoudFrom(const Samples& samples, float from, float to) {
  const int first = nanommo::SamplesIn(from);
  const int last =
      std::min(nanommo::SamplesIn(to), static_cast<int>(std::ssize(samples)));
  double sum = 0.0;
  for (int i = first; i < last; ++i) {
    sum += samples[i] * samples[i];
  }
  return std::sqrt(static_cast<float>(sum / (nanommo::SamplesIn(to) - first)));
}

}  // namespace

TEST(Clatter, StartsAtOnceAndAClackIsGoneWithin15Milliseconds) {
  for (uint32_t seed = 1; seed <= kSeeds; ++seed) {
    Noise noise(seed);
    const Samples clack = Clatter(noise, 1);
    ASSERT_TRUE(Finite(clack));
    EXPECT_NEAR(nanommo::Peak(clack), 1.0f, 0.001f);
    const float start = LoudFrom(clack, 0.0f, 0.003f);
    EXPECT_GT(start, 0.1f);
    EXPECT_LT(LoudFrom(clack, 0.015f, 0.02f), 0.1f * start);
  }
}

TEST(Clatter, IsHardestAtItsFirstClack) {
  for (uint32_t seed = 1; seed <= kSeeds; ++seed) {
    Noise noise(seed);
    const Samples clatter = Clatter(noise, 6);
    EXPECT_GT(LoudFrom(clatter, 0.0f, 0.015f),
              1.5f * LoudFrom(clatter, 0.06f, 0.18f));
    EXPECT_LT(nanommo::SamplesIn(0.1f), std::ssize(clatter));
    EXPECT_GT(nanommo::SamplesIn(0.3f), std::ssize(clatter));
  }
}

TEST(Rattle, FitsIntoAStep) {
  for (uint32_t seed = 1; seed <= kSeeds; ++seed) {
    Noise noise(seed);
    const Samples rattle = Rattle(noise);
    ASSERT_TRUE(Finite(rattle));
    EXPECT_LE(nanommo::Peak(rattle), 1.0f);
    EXPECT_LT(std::ssize(rattle), nanommo::SamplesIn(0.2f));
  }
}

TEST(Crumble, IsLoudestAsTheBodyLandsAndThinsOut) {
  for (const Remains& remains :
       {Remains{.height = 1.1f, .down = 0.7f}, Remains{.height = 2.05f},
        Remains{.height = 4.5f}}) {
    for (uint32_t seed = 1; seed <= kSeeds; ++seed) {
      const Samples crumble = Crumble(remains, seed);
      ASSERT_TRUE(Finite(crumble));
      EXPECT_LE(nanommo::Peak(crumble), 1.0f);
      const float down = remains.down;
      const float landing = LoudFrom(crumble, down - 0.05f, down + 0.2f);
      EXPECT_GT(landing, 1.5f * LoudFrom(crumble, 0.2f, down - 0.1f));
      EXPECT_GT(landing, 3.0f * LoudFrom(crumble, down + 0.4f, down + 0.7f));
      EXPECT_LT(std::abs(crumble.back()), 0.001f);
    }
  }
}

TEST(Crumble, DiffersFromTakeToTake) {
  EXPECT_EQ(Crumble({}, 1), Crumble({}, 1));
  EXPECT_NE(Crumble({}, 1), Crumble({}, 2));
}
