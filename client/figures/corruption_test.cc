#include "client/figures/corruption.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include <raylib.h>
#include <raymath.h>
#include "gtest/gtest.h"

#include "client/render/cells.h"

namespace {

using nanommo::CellCorner;
using nanommo::Cuboid;

constexpr float kPitch = 0.05f;

struct Body {
  std::vector<Vector3> corners;
  std::vector<Vector3> normals;
  Mesh mesh{};
};

Body Ellipsoid(Vector3 half) {
  Body body;
  constexpr int kRound = 24;
  constexpr int kUp = 12;
  const auto normal = [](int i, int j) {
    const float turn = 2.0f * PI * static_cast<float>(i) / kRound;
    const float up = PI * (static_cast<float>(j) / kUp - 0.5f);
    return Vector3{std::cos(up) * std::cos(turn), std::sin(up),
                   std::cos(up) * std::sin(turn)};
  };
  for (int j = 0; j < kUp; ++j) {
    for (int i = 0; i < kRound; ++i) {
      for (const auto& [di, dj] :
           {std::pair{0, 0}, {1, 1}, {1, 0}, {0, 0}, {0, 1}, {1, 1}}) {
        body.normals.push_back(normal(i + di, j + dj));
        body.corners.push_back(Vector3Multiply(body.normals.back(), half));
      }
    }
  }
  body.mesh.vertexCount = static_cast<int>(body.corners.size());
  body.mesh.triangleCount = body.mesh.vertexCount / 3;
  body.mesh.vertices = &body.corners[0].x;
  body.mesh.normals = &body.normals[0].x;
  return body;
}

float AreaOf(const std::vector<CellCorner>& skin) {
  float area = 0.0f;
  for (std::size_t k = 0; k + 2 < skin.size(); k += 3) {
    area += 0.5f * Vector3Length(Vector3CrossProduct(
                       Vector3Subtract(skin[k + 1].at, skin[k].at),
                       Vector3Subtract(skin[k + 2].at, skin[k].at)));
  }
  return area;
}

TEST(Infest, CoversAPartOfABodyAroundOnePlace) {
  constexpr Vector3 kHalf{0.5f, 0.9f, 0.5f};
  const Body body = Ellipsoid(kHalf);
  const float surface = 4.0f * PI * 0.55f;
  for (uint32_t seed = 1; seed < 7; ++seed) {
    const std::vector<CellCorner> skin =
        nanommo::Infest(body.mesh, kPitch, seed).skin;
    ASSERT_FALSE(skin.empty()) << seed;
    ASSERT_EQ(skin.size() % 3, 0) << seed;
    Vector3 middle{};
    for (const CellCorner& corner : skin) {
      middle = Vector3Add(middle, Vector3Divide(corner.at, kHalf));
    }
    EXPECT_GT(AreaOf(skin), 0.04f * surface) << seed;
    EXPECT_LT(AreaOf(skin), 0.4f * surface) << seed;
    EXPECT_GT(Vector3Length(middle) / static_cast<float>(skin.size()), 0.45f)
        << seed;
  }
}

TEST(Infest, LiesCloseToTheBody) {
  const Body body = Ellipsoid({0.6f, 0.6f, 0.6f});
  std::size_t blocks = 0;
  for (uint32_t seed = 1; seed < 7; ++seed) {
    const nanommo::Infested infested = nanommo::Infest(body.mesh, kPitch, seed);
    for (const CellCorner& corner : infested.skin) {
      EXPECT_NEAR(Vector3Length(corner.at), 0.6f, 0.3f * kPitch) << seed;
    }
    blocks += infested.cells.size();
    for (const Cuboid& cell : infested.cells) {
      const float out = std::abs(nanommo::Axis(cell.middle, cell.axis)) +
                        nanommo::Axis(cell.half, cell.axis);
      EXPECT_LT(out, 0.6f + kPitch) << seed;
    }
  }
  EXPECT_GT(blocks, 0);
}

TEST(Infest, EndsAlongTheGrid) {
  const Body body = Ellipsoid({0.6f, 0.6f, 0.6f});
  const std::vector<CellCorner> skin =
      nanommo::Infest(body.mesh, kPitch, 2).skin;
  int rims = 0;
  for (std::size_t k = 0; k + 5 < skin.size(); k += 3) {
    for (int axis = 0; axis < 3; ++axis) {
      const bool rim =
          Vector3Length(skin[k + 5].at) - Vector3Length(skin[k].at) >
              0.1f * kPitch &&
          std::ranges::all_of(
              std::span(skin).subspan(k, 6), [axis](const CellCorner& corner) {
                return std::abs(nanommo::Axis(corner.normal, axis)) == 1.0f;
              });
      if (rim) {
        ++rims;
        const float at = 0.5f *
                         (nanommo::Axis(skin[k].at, axis) +
                          nanommo::Axis(skin[k + 5].at, axis)) /
                         kPitch;
        EXPECT_NEAR(at, std::round(at), 0.01f);
        k += 3;
        break;
      }
    }
  }
  EXPECT_GT(rims, 20);
}

TEST(Infest, FollowsTheBonesOfTheBody) {
  Body body = Ellipsoid({0.5f, 0.9f, 0.5f});
  std::vector<unsigned char> bones;
  std::vector<float> weights;
  for (const Vector3& corner : body.corners) {
    const float upper = std::clamp(0.5f + corner.y, 0.0f, 1.0f);
    bones.insert(bones.end(), {4, 9, 0, 0});
    weights.insert(weights.end(), {1.0f - upper, upper, 0.0f, 0.0f});
  }
  body.mesh.boneIndices = bones.data();
  body.mesh.boneWeights = weights.data();
  int blended = 0;
  for (const CellCorner& corner : nanommo::Infest(body.mesh, kPitch, 2).skin) {
    const float second = corner.weights[0];
    const float upper = corner.bones[0] == 9 ? 1.0f - second : second;
    EXPECT_NEAR(upper, std::clamp(0.5f + corner.at.y, 0.0f, 1.0f), 0.08f);
    blended += second > 0.0f ? 1 : 0;
  }
  EXPECT_GT(blended, 0);
}

}  // namespace
