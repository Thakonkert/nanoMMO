#include "client/figures/face.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

#include "common/content/content.h"
#include "common/content/figures.h"

namespace {

using nanommo::FacePiece;

Vector2 MiddleOf(const FacePiece& piece) {
  Vector2 middle{};
  for (const Vector2 corner : piece.outline) {
    middle.x += corner.x / static_cast<float>(piece.outline.size());
    middle.y += corner.y / static_cast<float>(piece.outline.size());
  }
  return middle;
}

std::pair<float, float> HeightsAt(const FacePiece& piece, float x) {
  const auto [left, right] =
      std::ranges::minmax(piece.outline, {}, &Vector2::x);
  x = std::clamp(x, left.x, right.x);
  float low = std::numeric_limits<float>::max();
  float high = std::numeric_limits<float>::lowest();
  for (std::size_t i = 0; i < piece.outline.size(); ++i) {
    const Vector2 a = piece.outline[i];
    const Vector2 b = piece.outline[(i + 1) % piece.outline.size()];
    if (x < std::min(a.x, b.x) || x > std::max(a.x, b.x)) {
      continue;
    }
    const float y =
        a.x == b.x ? a.y : std::lerp(a.y, b.y, (x - a.x) / (b.x - a.x));
    low = std::min(low, y);
    high = std::max(high, y);
  }
  return {low, high};
}

float Area(const FacePiece& piece) {
  float twice = 0.0f;
  for (std::size_t i = 0; i < piece.outline.size(); ++i) {
    const Vector2 a = piece.outline[i];
    const Vector2 b = piece.outline[(i + 1) % piece.outline.size()];
    twice += a.y * b.x - a.x * b.y;
  }
  return 0.5f * twice;
}

}  // namespace

TEST(Face, HasALineOverAndUnderEachShapeOfTheEyes) {
  const nanommo::figures::Figures figures =
      nanommo::ReadContent(NANOMMO_CONTENT)->figures;
  ASSERT_EQ(figures.eyes_size(), 3);
  ASSERT_EQ(figures.eye_lines_size(), 2);
  for (int shape = 0; shape < figures.eyes_size(); ++shape) {
    EXPECT_EQ(nanommo::EyePieces(figures, {.eyes = shape, .lines = 0}).size(),
              1u);
    const std::vector<FacePiece> pieces =
        nanommo::EyePieces(figures, {.eyes = shape, .lines = 1});
    ASSERT_GT(pieces.size(), 2u);
    const FacePiece& eye = pieces.front();
    EXPECT_FALSE(eye.line);
    int over = 0;
    int under = 0;
    for (const FacePiece& piece : pieces) {
      EXPECT_GT(Area(piece), 0.0f) << shape;
      if (piece.line) {
        const Vector2 middle = MiddleOf(piece);
        const auto [low, high] = HeightsAt(eye, middle.x);
        over += middle.y > high ? 1 : 0;
        under += middle.y < low ? 1 : 0;
      }
    }
    EXPECT_GT(over, 0) << shape;
    EXPECT_GT(under, 0) << shape;
    EXPECT_EQ(over + under, static_cast<int>(pieces.size()) - 1) << shape;
  }
}

TEST(Face, IsBlankWithoutPiecesInTheContent) {
  EXPECT_TRUE(nanommo::EyePieces({}, {}).empty());
  EXPECT_TRUE(nanommo::EyePieces({}, {.eyes = 2, .lines = 1}).empty());
  EXPECT_TRUE(nanommo::MouthPieces({}, {.mouth = 1}).empty());
}

TEST(Face, HasAMouthInTwoHalvesThatMeetInTheMiddle) {
  const nanommo::figures::Figures figures =
      nanommo::ReadContent(NANOMMO_CONTENT)->figures;
  ASSERT_EQ(figures.mouths_size(), 4);
  EXPECT_TRUE(nanommo::MouthPieces(figures, {.mouth = 0}).empty());
  for (int mouth = 1; mouth < figures.mouths_size(); ++mouth) {
    const std::vector<FacePiece> halves =
        nanommo::MouthPieces(figures, {.mouth = mouth});
    ASSERT_EQ(halves.size(), 2u) << mouth;
    const auto& [left, right] = std::tie(halves[0], halves[1]);
    EXPECT_FLOAT_EQ(std::ranges::min(left.outline, {}, &Vector2::x).x, 0.0f);
    EXPECT_FLOAT_EQ(std::ranges::max(right.outline, {}, &Vector2::x).x, 0.0f);
    EXPECT_GT(Area(left), 0.0f) << mouth;
    EXPECT_NEAR(Area(left), Area(right), 1e-4f) << mouth;
    EXPECT_NE(left.color, right.color) << mouth;
  }
}
