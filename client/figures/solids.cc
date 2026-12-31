#include "client/figures/solids.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
#include <utility>
#include <vector>

#include <raymath.h>

namespace nanommo {

namespace {

Vector3 Metres(const figures::Offset& offset, float metre) {
  return {offset.x() * metre, offset.y() * metre, offset.z() * metre};
}

}  // namespace

int BoneNamed(const Model& model, const char* name) {
  for (int i = 0; i < static_cast<int>(model.skeleton.boneCount); ++i) {
    if (std::string_view(name) == model.skeleton.bones[i].name) {
      return i;
    }
  }
  return -1;
}

std::vector<Solid> SolidsOf(const Model& model,
                            const std::vector<figures::Part>& parts,
                            float metre) {
  std::vector<Solid> solids;
  const Transform* rest = model.skeleton.bindPose;
  for (const figures::Part& part : parts) {
    const int bone = BoneNamed(model, part.bone().c_str());
    const int from =
        part.from().empty() ? bone : BoneNamed(model, part.from().c_str());
    const int to = BoneNamed(model, part.to().c_str());
    if (bone < 0 || from < 0) {
      continue;
    }
    Solid solid{.start = Vector3Add(rest[from].translation,
                                    Metres(part.from_offset(), metre)),
                .color = GetColor(part.color()),
                .bone = bone,
                .surface = part.surface()};
    if (part.shape() == figures::Part::SHAPE_BALL) {
      solid.ball = true;
      solid.end = solid.start;
      solid.size = Metres(part.size(), metre);
    } else if (part.shape() == figures::Part::SHAPE_LIMB && to >= 0) {
      solid.end =
          Vector3Add(rest[to].translation, Metres(part.to_offset(), metre));
      solid.size = {part.start_radius() * metre, part.end_radius() * metre,
                    0.0f};
      solid.flatten = part.flatten() > 0.0f ? part.flatten() : 1.0f;
    } else {
      continue;
    }
    solids.push_back(solid);
  }
  return solids;
}

std::pair<Vector3, Vector3> Across(Vector3 axis) {
  const Vector3 hint = std::fabs(axis.x) > 0.8f ? Vector3{0.0f, 0.0f, 1.0f}
                                                : Vector3{1.0f, 0.0f, 0.0f};
  const Vector3 u = Vector3Normalize(
      Vector3Subtract(hint, Vector3Scale(axis, Vector3DotProduct(hint, axis))));
  return {u, Vector3CrossProduct(axis, u)};
}

float Thickness(const Solid& solid) {
  const auto& [x, y, z] = solid.size;
  return solid.ball ? std::min({x, y, z})
                    : std::min(x, y) * std::min(solid.flatten, 1.0f);
}

SolidField::SolidField(const Solid& solid)
    : start_(solid.start),
      axes_{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}},
      length_(Vector3Distance(solid.start, solid.end)),
      radius_(solid.size.x),
      taper_(0.0f) {
  const auto& [x, y, z] = solid.size;
  if (solid.ball) {
    squeeze_ = {1.0f / x, 1.0f / y, 1.0f / z};
    radius_ = 1.0f;
    scale_ = std::min({x, y, z});
    return;
  }
  squeeze_ = {1.0f, 1.0f / solid.flatten, 1.0f};
  scale_ = std::min(solid.flatten, 1.0f);
  if (length_ > 0.0f) {
    const Vector3 along =
        Vector3Scale(Vector3Subtract(solid.end, solid.start), 1.0f / length_);
    const auto [u, v] = Across(along);
    axes_ = {u, v, along};
    taper_ = (y - x) / length_;
  }
}

SolidField::Reading SolidField::At(Vector3 p) const {
  const Vector3 off = Vector3Subtract(p, start_);
  const float along = Vector3DotProduct(off, axes_[2]);
  const float beside = std::clamp(along, 0.0f, length_);
  const Vector3 round =
      Vector3Multiply({Vector3DotProduct(off, axes_[0]),
                       Vector3DotProduct(off, axes_[1]), along - beside},
                      squeeze_);
  const float from_middle = Vector3Length(round);
  Vector3 slope = Vector3Scale(Vector3Multiply(round, squeeze_),
                               scale_ / std::max(from_middle, 1e-9f));
  if (beside == along) {
    slope.z -= taper_ * scale_;
  }
  return {.distance = (from_middle - radius_ - taper_ * beside) * scale_,
          .slope = Vector3Add(Vector3Add(Vector3Scale(axes_[0], slope.x),
                                         Vector3Scale(axes_[1], slope.y)),
                              Vector3Scale(axes_[2], slope.z))};
}

}  // namespace nanommo
