#include "client/sound/collapse.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "gtest/gtest.h"

#include "client/sound/synth.h"

namespace {

using nanommo::Samples;

float LoudFrom(const Samples& samples, float from, float to) {
  const int first = nanommo::SamplesIn(from);
  const int last = nanommo::SamplesIn(to);
  double sum = 0.0;
  for (int i = first; i < last; ++i) {
    sum += samples.at(i) * samples.at(i);
  }
  return std::sqrt(static_cast<float>(sum / (last - first)));
}

}  // namespace

TEST(Collapse, RumblesUntilTheTopLandsAndRollsOn) {
  constexpr float kLands = 1.1f;
  for (uint32_t seed = 1; seed <= 4; ++seed) {
    const Samples fall = nanommo::Collapse(seed, kLands);
    ASSERT_TRUE(std::ranges::all_of(
        fall, [](float sample) { return std::isfinite(sample); }));
    EXPECT_LE(nanommo::Peak(fall), 1.0f);
    const float landing = LoudFrom(fall, kLands, kLands + 0.2f);
    const float falling = LoudFrom(fall, 0.4f, kLands);
    EXPECT_GT(landing, 1.4f * falling);
    EXPECT_GT(falling, 0.2f * landing);
    EXPECT_GT(LoudFrom(fall, kLands + 0.6f, kLands + 1.2f), 0.05f * landing);
    EXPECT_LT(std::abs(fall.back()), 0.001f);
  }
}

TEST(Collapse, DiffersFromTakeToTake) {
  EXPECT_EQ(nanommo::Collapse(1, 1.1f), nanommo::Collapse(1, 1.1f));
  EXPECT_NE(nanommo::Collapse(1, 1.1f), nanommo::Collapse(2, 1.1f));
}
