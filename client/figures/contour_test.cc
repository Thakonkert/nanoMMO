#include "client/figures/contour.h"

#include <cmath>
#include <cstddef>

#include <gtest/gtest.h>
#include <raymath.h>

namespace {

using nanommo::Contour;
using nanommo::ContourOf;

constexpr Vector3 kLow{-1.0f, -1.0f, -1.0f};
constexpr Vector3 kHigh{1.0f, 1.0f, 1.0f};
constexpr float kCell = 0.05f;

float Ring(Vector3 p) {
  return std::hypot(std::hypot(p.x, p.z) - 0.6f, p.y) - 0.1f;
}

TEST(Contour, SkipsBlocksWithoutChangingTheSurface) {
  const Contour whole =
      ContourOf([](Vector3 p) { return 1e-3f * Ring(p); }, kLow, kHigh, kCell);
  const Contour contour = ContourOf(Ring, kLow, kHigh, kCell);

  ASSERT_GT(contour.faces.size(), 0u);
  EXPECT_EQ(contour.faces, whole.faces);
  ASSERT_EQ(contour.points.size(), whole.points.size());
  for (std::size_t i = 0; i < whole.points.size(); ++i) {
    EXPECT_EQ(Vector3Distance(contour.points[i], whole.points[i]), 0.0f);
  }
}

TEST(Contour, TurnsItsFacesOutward) {
  const Contour contour = ContourOf(
      [](Vector3 p) { return Vector3Length(p) - 0.7f; }, kLow, kHigh, kCell);

  for (std::size_t i = 0; i < contour.faces.size(); i += 3) {
    const Vector3 a = contour.points[contour.faces[i]];
    const Vector3 b = contour.points[contour.faces[i + 1]];
    const Vector3 c = contour.points[contour.faces[i + 2]];
    const Vector3 normal =
        Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
    EXPECT_GT(Vector3DotProduct(normal, a), 0.0f);
  }
}

}  // namespace
