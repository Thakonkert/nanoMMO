#include "client/figures/hair.h"

#include <algorithm>
#include <map>
#include <utility>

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
