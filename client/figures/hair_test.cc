#include "client/figures/hair.h"

#include <algorithm>
#include <array>
#include <map>
#include <numeric>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <raymath.h>

#include "common/content/content.h"

TEST(Hair, GrowsAClosedSurfaceForEachStyle) {
  const nanommo::Content content = *nanommo::ReadContent(NANOMMO_CONTENT);
  for (const nanommo::figures::Hair& style : content.figures.hairs()) {
    if (!style.has_locks()) {
      continue;
    }
    const nanommo::Grown grown = nanommo::Grow(
        style.locks(), [](Vector3 p) { return Vector3Length(p) + 1.0f; });
    std::map<std::pair<int, int>, int> edges;
    for (const auto& triangle : grown.triangles) {
      for (int k = 0; k < 3; ++k) {
        const int a = triangle.at(k);
        const int b = triangle.at((k + 1) % 3);
        ++edges[{std::min(a, b), std::max(a, b)}];
      }
    }
    EXPECT_GT(grown.triangles.size(), 200u) << style.name();
    EXPECT_EQ(std::ranges::count_if(
                  edges, [](const auto& edge) { return edge.second < 2; }),
              0)
        << style.name();
  }
}

TEST(Hair, PutsLightOnSomeOfTheLocksWhichDifferByTheWay) {
  const nanommo::Grown grown = {
      .points = {{-0.1f, 0.5f, 1.0f}, {0.1f, 0.5f, 1.0f}, {0.0f, 0.6f, 1.0f}},
      .normals = std::vector<Vector3>(3, {0.0f, 0.0f, 1.0f}),
      .triangles = std::vector<std::array<int, 3>>(200, {0, 1, 2}),
      .shades = std::vector<float>(200, 1.0f),
      .locks =
          [] {
            std::vector<int> locks(200);
            std::iota(locks.begin(), locks.end(), -1);
            return locks;
          }(),
  };

  const std::vector<float> one = nanommo::Lit(grown, 0);
  const std::vector<float> other = nanommo::Lit(grown, 1);

  const auto [darkest, lightest] = std::ranges::minmax(one);
  EXPECT_FLOAT_EQ(lightest, 1.0f);
  EXPECT_FLOAT_EQ(one[0], darkest);
  EXPECT_GT(std::ranges::count(one, lightest), 10);
  EXPECT_GT(std::ranges::count(one, darkest), 50);
  EXPECT_EQ(one, nanommo::Lit(grown, 0));
  EXPECT_NE(one, other);
}
