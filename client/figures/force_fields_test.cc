#include "client/figures/force_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include <raymath.h>
#include "gtest/gtest.h"

#include "common/terrain/hexagon.h"

using nanommo::ForceFields;
using nanommo::Hexagon;

TEST(ForceFields, LaysClosedRowsOfTilesOnAHexagon) {
  const ForceFields::Wall wall = ForceFields::Lay(7.0f, 13.0f);
  constexpr std::size_t kCorners = 8;
  const std::size_t tiles = wall.at.size() / kCorners;
  EXPECT_EQ(tiles % (6 * ForceFields::kTiles), 0u);
  EXPECT_EQ(wall.indices.size(), tiles * 12);
  float top = 0.0f;
  for (const Vector3& at : wall.at) {
    EXPECT_NEAR(Hexagon::Out(at.x, at.z), 7.0f, 1e-3f);
    EXPECT_GE(at.y, -1e-3f);
    top = std::max(top, at.y);
  }
  EXPECT_NEAR(top, 13.0f, 1.0f);
}

TEST(ForceFields, FoldsATileAtACornerIntoTwoFaces) {
  const ForceFields::Wall wall = ForceFields::Lay(7.0f, 13.0f);
  int folded = 0;
  for (std::size_t half = 0; half < wall.at.size(); half += 8) {
    const float turn =
        Vector3DotProduct(wall.normals[half], wall.normals[half + 4]);
    folded += turn < 0.99f ? 1 : 0;
    EXPECT_GE(turn, 0.49f);
  }
  const auto rows =
      static_cast<int>(wall.at.size()) / (8 * 6 * ForceFields::kTiles);
  EXPECT_EQ(folded, 6 * (rows / 2));
}

TEST(ForceFields, FacesOutward) {
  const ForceFields::Wall wall = ForceFields::Lay(7.0f, 5.0f);
  for (std::size_t k = 0; k < wall.at.size(); ++k) {
    EXPECT_GT(
        wall.normals[k].x * wall.at[k].x + wall.normals[k].z * wall.at[k].z,
        0.0f);
  }
}
