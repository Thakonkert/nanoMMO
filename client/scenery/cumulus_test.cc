#include "client/scenery/cumulus.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "gtest/gtest.h"

namespace {

using nanommo::CloudLobe;

TEST(Cumulus, IsAboutAMeterLongAndAsTallAsAsked) {
  for (const float tall : {0.22f, 0.4f}) {
    for (uint32_t seed = 0; seed < 50; ++seed) {
      float from = 0.0f;
      float to = 0.0f;
      float top = 0.0f;
      for (const CloudLobe& lobe : nanommo::CumulusLobes(seed, tall)) {
        from = std::min(from, lobe.at.x - lobe.radius);
        to = std::max(to, lobe.at.x + lobe.radius);
        top = std::max(top, lobe.at.y + lobe.radius);
      }
      EXPECT_GT(to - from, 0.75f) << seed;
      EXPECT_LT(to - from, 1.2f) << seed;
      EXPECT_GT(top, 0.55f * tall) << seed;
      EXPECT_LT(top, 1.1f * tall) << seed;
    }
  }
}

TEST(Cumulus, StandsOnItsFootWithoutLooseLobes) {
  for (uint32_t seed = 0; seed < 50; ++seed) {
    const std::vector<CloudLobe> lobes = nanommo::CumulusLobes(seed, 0.4f);
    for (const CloudLobe& lobe : lobes) {
      const bool stands = lobe.at.y < lobe.radius;
      const bool rests =
          std::ranges::any_of(lobes, [&lobe](const CloudLobe& other) {
            return other.at.y < lobe.at.y &&
                   std::hypot(other.at.x - lobe.at.x, other.at.y - lobe.at.y,
                              other.at.z - lobe.at.z) <
                       lobe.radius + other.radius;
          });
      EXPECT_TRUE(stands || rests) << seed;
    }
  }
}

TEST(Cumulus, ShadesTheLandUnderEachLobe) {
  for (uint32_t seed = 0; seed < 50; ++seed) {
    const std::vector<CloudLobe> lobes = nanommo::CumulusLobes(seed, 0.4f);
    const std::vector<CloudLobe> disks = nanommo::CumulusShade(lobes, 5);
    EXPECT_EQ(disks.size(), 5u);
    for (const CloudLobe& lobe : lobes) {
      EXPECT_TRUE(std::ranges::any_of(disks, [&lobe](const CloudLobe& disk) {
        return std::hypot(disk.at.x - lobe.at.x, disk.at.z - lobe.at.z) <
               disk.radius;
      })) << seed;
    }
  }
}

}  // namespace
