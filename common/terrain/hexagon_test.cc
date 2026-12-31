#include "common/terrain/hexagon.h"

#include <array>
#include <cmath>
#include <cstddef>

#include "gtest/gtest.h"

using nanommo::Hexagon;
using nanommo::Place;

TEST(Hexagon, ItsCornersAndTheMiddlesOfItsSidesAreOnIt) {
  const std::array<Place, 6> corners = Hexagon::Corners(7.0f);
  for (std::size_t k = 0; k < corners.size(); ++k) {
    const Place& a = corners[k];
    const Place& b = corners[(k + 1) % corners.size()];
    EXPECT_NEAR(Hexagon::Out(a.x, a.z), 7.0f, 1e-4f);
    EXPECT_NEAR(Hexagon::Out((a.x + b.x) / 2.0f, (a.z + b.z) / 2.0f), 7.0f,
                1e-4f);
    EXPECT_NEAR(std::hypot(a.x, a.z), 7.0f * Hexagon::kCorner, 1e-4f);
    EXPECT_NEAR(std::hypot(b.x - a.x, b.z - a.z), 7.0f * Hexagon::kCorner,
                1e-4f);
  }
}

TEST(Hexagon, GrowsWithTheDistanceFromTheMiddle) {
  EXPECT_FLOAT_EQ(Hexagon::Out(0.0f, 0.0f), 0.0f);
  EXPECT_FLOAT_EQ(Hexagon::Out(0.0f, -3.0f), 3.0f);
  EXPECT_LT(Hexagon::Out(3.0f, 0.0f), 3.0f);
}
