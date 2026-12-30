#include "client/figures/cover.h"

#include <optional>
#include <vector>

#include "gtest/gtest.h"

namespace {

constexpr nanommo::Viewpoint kSight{.eye = {0.0f, 1.0f, 0.0f},
                                    .forward = {0.0f, 0.0f, 1.0f}};

nanommo::Stature Body(float z) {
  return {.at = {0.0f, 0.0f, z}, .half_wide = 0.5f, .half_long = 0.75f};
}

}  // namespace

TEST(Cover, BringsTheStrokesInAndBehindABodyBeforeIt) {
  const std::vector<nanommo::Stature> struck = {Body(8.0f)};

  const std::optional<nanommo::HiddenDepths> cover =
      nanommo::CoverOf(kSight, {0.0f, 0.0f, 10.0f}, struck);

  ASSERT_TRUE(cover);
  EXPECT_FLOAT_EQ(cover->front, 7.0f);
  EXPECT_FLOAT_EQ(nanommo::Uncovered(6.0f, *cover), 6.0f);
  EXPECT_FLOAT_EQ(nanommo::Uncovered(8.0f, *cover), 7.0f);
  EXPECT_FLOAT_EQ(nanommo::Uncovered(10.0f, *cover), 7.0f);
  EXPECT_FLOAT_EQ(nanommo::Uncovered(12.5f, *cover), 9.0f);
}

TEST(Cover, StaysBehindACasterWhoIsNearer) {
  const std::vector<nanommo::Stature> struck = {Body(7.0f)};

  const std::optional<nanommo::HiddenDepths> cover =
      nanommo::CoverOf(kSight, {0.0f, 0.0f, 5.75f}, struck);

  ASSERT_TRUE(cover);
  EXPECT_FLOAT_EQ(cover->front, 6.15f);
}

TEST(Cover, TakesTheNearestOfSeveralBodies) {
  const std::vector<nanommo::Stature> struck = {Body(9.0f), Body(6.0f)};

  const std::optional<nanommo::HiddenDepths> cover =
      nanommo::CoverOf(kSight, {0.0f, 0.0f, 12.0f}, struck);

  ASSERT_TRUE(cover);
  EXPECT_FLOAT_EQ(cover->front, 5.0f);
  EXPECT_FLOAT_EQ(nanommo::Uncovered(9.5f, *cover), 5.0f);
  EXPECT_FALSE(nanommo::CoverOf(kSight, {0.0f, 0.0f, 12.0f}, {}));
}

TEST(Cover, LeavesTheGroundUnderTheFeet) {
  EXPECT_TRUE(nanommo::StandsBefore(nanommo::skills::Fx::STARBURST));
  EXPECT_TRUE(nanommo::StandsBefore(nanommo::skills::Fx::BRUSH));
  EXPECT_FALSE(nanommo::StandsBefore(nanommo::skills::Fx::SHOCK));
  EXPECT_FALSE(nanommo::StandsBefore(nanommo::skills::Fx::SNOWFLAKE));
  EXPECT_FALSE(nanommo::StandsBefore(nanommo::skills::Fx::MOON));
}
