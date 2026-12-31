#include "client/figures/hair.h"

#include <algorithm>
#include <cstdint>
#include <ranges>
#include <set>

#include <raymath.h>
#include "gtest/gtest.h"

#include "common/content/content.h"

namespace {

// The shoulders, lower than the hair of a short style reaches.
float Shoulders(Vector3 p) {
  return Vector3Distance(p, {0.0f, -2.6f, 0.0f}) - 0.9f;
}

auto Styles(const nanommo::figures::Figures& figures) {
  return figures.hairs() |
         std::views::filter([](const nanommo::figures::Hair& style) {
           return !style.locks().layers().empty();
         });
}

}  // namespace

TEST(Hair, LaysLocksForEachStyleWithinItsBudget) {
  const nanommo::Content content = *nanommo::ReadContent(NANOMMO_CONTENT);
  for (const nanommo::figures::Hair& style : Styles(content.figures)) {
    const nanommo::Haircut cut = nanommo::Grow(style.locks(), Shoulders);
    EXPECT_GT(cut.triangles.size(), 500u) << style.name();
    EXPECT_LT(cut.triangles.size(), 3500u) << style.name();
    ASSERT_EQ(cut.locks.size(), cut.triangles.size());
    const std::set<int> locks(cut.locks.begin(), cut.locks.end());
    EXPECT_GT(locks.size(), 20u) << style.name();
    for (const auto& triangle : cut.triangles) {
      for (const int corner : triangle) {
        ASSERT_GE(corner, 0);
        ASSERT_LT(corner, cut.corners.size());
      }
    }
    for (const nanommo::Haircut::Corner& corner : cut.corners) {
      EXPECT_NEAR(Vector3Length(corner.normal), 1.0f, 1e-3f) << style.name();
      EXPECT_GE(corner.across, 0.0f);
      EXPECT_LE(corner.across, 1.0f);
    }
  }
}

TEST(Hair, CoversTheCrownAndLeavesTheFace) {
  const nanommo::Content content = *nanommo::ReadContent(NANOMMO_CONTENT);
  for (nanommo::figures::Hair style : Styles(content.figures)) {
    style.mutable_locks()->clear_beard();
    const nanommo::Haircut cut = nanommo::Grow(style.locks(), Shoulders);
    int crown = 0;
    int face = 0;
    for (const nanommo::Haircut::Corner& corner : cut.corners) {
      const Vector3 way = Vector3Normalize(corner.at);
      crown += way.y > 0.8f && way.z < 0.3f ? 1 : 0;
      face += way.z > 0.93f && way.y < -0.1f && way.y > -0.45f ? 1 : 0;
    }
    EXPECT_GT(crown, 20) << style.name();
    EXPECT_EQ(face, 0) << style.name();
  }
}

TEST(Hair, StaysOutOfTheBody) {
  const nanommo::Content content = *nanommo::ReadContent(NANOMMO_CONTENT);
  for (const nanommo::figures::Hair& style : Styles(content.figures)) {
    const nanommo::Haircut cut = nanommo::Grow(style.locks(), Shoulders);
    const float deepest = std::ranges::min(
        cut.corners | std::views::transform([](const auto& corner) {
          return Shoulders(corner.at);
        }));
    EXPECT_GT(deepest, -0.1f) << style.name();
  }
}

TEST(Hair, TonesDifferByLockAndPerson) {
  std::set<float> tones;
  int moved = 0;
  for (int lock = 0; lock < 40; ++lock) {
    const float tone = nanommo::ToneOf(lock, 0);
    EXPECT_GT(tone, 0.8f);
    EXPECT_LT(tone, 1.1f);
    EXPECT_FLOAT_EQ(tone, nanommo::ToneOf(lock, 0));
    tones.insert(tone);
    moved += tone != nanommo::ToneOf(lock, 1) ? 1 : 0;
  }
  EXPECT_GT(tones.size(), 30u);
  EXPECT_GT(moved, 30);
  EXPECT_FLOAT_EQ(nanommo::ToneOf(-1, 0), nanommo::ToneOf(-1, 3));
}
