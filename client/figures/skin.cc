#include "client/figures/skin.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <numeric>
#include <vector>

#include <meshoptimizer.h>
#include <raymath.h>

#include "client/figures/contour.h"
#include "client/render/spread.h"

namespace nanommo {

namespace {

constexpr int kTriangles = 6000;

}  // namespace

Flesh::Flesh(const std::vector<Solid>& solids, float blend) : blend_(blend) {
  if (solids.empty()) {
    return;
  }
  low_ = high_ = solids[0].start;
  for (const Solid& solid : solids) {
    parts_.push_back({.field = SolidField(solid),
                      .color = ColorNormalize(solid.color),
                      .bone = solid.bone});
    const float r = 1.5f * std::max(solid.flatten, 1.0f) *
                    std::max({solid.size.x, solid.size.y, solid.size.z});
    const Vector3 by = Vector3AddValue({r, r, r}, 4.0f * blend);
    for (const Vector3& end : {solid.start, solid.end}) {
      low_ = Vector3Min(low_, Vector3Subtract(end, by));
      high_ = Vector3Max(high_, Vector3Add(end, by));
    }
  }
}

Flesh::Reading Flesh::At(Vector3 p) const {
  Reading sum;
  for (const Part& part : parts_) {
    const SolidField::Reading reading = part.field.At(p);
    const float pull = std::exp(-reading.distance / blend_);
    sum.density += pull;
    sum.outward = Vector3Add(sum.outward, Vector3Scale(reading.slope, pull));
  }
  sum.outward = Vector3Scale(sum.outward, 1.0f / sum.density);
  return sum;
}

Vector3 Flesh::OntoSkin(Vector3 p) const {
  for (int step = 0; step < 3; ++step) {
    const auto [density, outward] = At(p);
    const float deep = blend_ * std::log(density);
    p = Vector3Add(p, Vector3Scale(outward, deep / Vector3LengthSqr(outward)));
  }
  return p;
}

SkinCorner Flesh::CornerAt(Vector3 p) const {
  std::array<float, 128> pulls{};
  Vector3 outward{};
  Vector4 color{};
  float colors = 0.0f;
  for (const Part& part : parts_) {
    const auto [distance, slope] = part.field.At(p);
    const float pull = std::exp(-distance / blend_);
    pulls[part.bone] += pull;
    outward = Vector3Add(outward, Vector3Scale(slope, pull));
    const float share = std::exp(-8.0f * distance / blend_);
    color = Vector4Add(color, Vector4Scale(part.color, share));
    colors += share;
  }
  std::array<unsigned char, 128> bones{};
  std::iota(bones.begin(), bones.end(), 0);
  std::ranges::partial_sort(bones, bones.begin() + 4, std::greater(),
                            [&](int bone) { return pulls[bone]; });
  SkinCorner corner{
      .at = p,
      .normal = Vector3Normalize(outward),
      .color = ColorFromNormalized(Vector4Scale(color, 1.0f / colors))};
  float total = 0.0f;
  for (int i = 0; i < 4; ++i) {
    corner.bones[i] = bones[i];
    total += pulls[bones[i]];
  }
  for (int i = 0; i < 4; ++i) {
    corner.weights[i] = pulls[bones[i]] / total;
  }
  return corner;
}

std::vector<SkinCorner> Flesh::Skin() const {
  if (parts_.empty()) {
    return {};
  }
  float steepest = 1.0f;
  for (const Part& part : parts_) {
    steepest = std::max(steepest, part.field.steepest());
  }
  auto [points, faces] = ContourOf(
      [&](Vector3 p) { return -blend_ * std::log(At(p).density) / steepest; },
      low_, high_, 0.75f * blend_);
  Spread(static_cast<int>(points.size()),
         [&](int i) { points[i] = OntoSkin(points[i]); });
  faces.resize(meshopt_simplify(
      faces.data(), faces.data(), faces.size(), &points[0].x, points.size(),
      sizeof(Vector3), std::min<std::size_t>(faces.size(), 3 * kTriangles),
      0.01f));
  points.resize(meshopt_optimizeVertexFetch(points.data(), faces.data(),
                                            faces.size(), points.data(),
                                            points.size(), sizeof(Vector3)));

  std::vector<SkinCorner> corners(points.size());
  Spread(static_cast<int>(points.size()),
         [&](int i) { corners[i] = CornerAt(points[i]); });
  std::vector<SkinCorner> skin;
  skin.reserve(faces.size());
  for (const unsigned int corner : faces) {
    skin.push_back(corners[corner]);
  }
  return skin;
}

}  // namespace nanommo
