#include "client/render/cube.h"

#include <gtest/gtest.h>
#include <raylib.h>
#include <raymath.h>

namespace nanommo {
namespace {

Vector3 Middle(const Cube& cube, float seconds) {
  return Vector3Transform({0.0f, 0.0f, 0.0f}, PlaceOf(cube, seconds));
}

TEST(Cube, StandsAtItsPlaceWithItsSizeAndYaw) {
  const Cube cube{.position = {3.0f, 1.0f, -2.0f},
                  .size = {4.0f, 2.0f, 1.0f},
                  .yaw = 90.0f};
  const Vector3 end =
      Vector3Transform({0.5f, 0.5f, 0.0f}, PlaceOf(cube, 12.0f));
  EXPECT_NEAR(end.x, 3.0f, 1e-4f);
  EXPECT_NEAR(end.y, 2.0f, 1e-4f);
  EXPECT_NEAR(end.z, -4.0f, 1e-4f);
}

TEST(Cube, ADriftingOneBobsAboveItsPlace) {
  const Cube cube{.position = {3.0f, 1.0f, -2.0f}, .drifts = true};
  for (float seconds = 0.0f; seconds < 60.0f; seconds += 0.25f) {
    const Vector3 at = Middle(cube, seconds);
    EXPECT_NEAR(at.x, 3.0f, 1e-4f);
    EXPECT_NEAR(at.z, -2.0f, 1e-4f);
    EXPECT_GE(at.y, 1.2f - 1e-4f);
    EXPECT_LE(at.y, 1.6f + 1e-4f);
  }
}

}  // namespace
}  // namespace nanommo
