#ifndef NANOMMO_CLIENT_FIGURES_SOLIDS_H_
#define NANOMMO_CLIENT_FIGURES_SOLIDS_H_

#include <array>
#include <cmath>
#include <utility>
#include <vector>

#include <raylib.h>

#include "common/content/figures.pb.h"

namespace nanommo {

struct Solid {
  bool ball = false;
  Vector3 start{};
  Vector3 end{};
  Vector3 size{};
  float flatten = 1.0f;
  Color color{};
  int bone = 0;
  figures::Surface surface = figures::BARE;
};

int BoneNamed(const Model& model, const char* name);

std::vector<Solid> SolidsOf(const Model& model,
                            const std::vector<figures::Part>& parts,
                            float metre);

std::pair<Vector3, Vector3> Across(Vector3 axis);

float Thickness(const Solid& solid);

/// Distances to one solid, with the work that all points share done once.
/// Balls and limbs are the same shape here: a limb of length 0 is a ball.
class SolidField {
 public:
  struct Reading {
    /// Below 0 inside. A lower bound on stretched solids.
    float distance = 0.0f;
    /// Of the distance, by the place.
    Vector3 slope{};
  };

  explicit SolidField(const Solid& solid);

  Reading At(Vector3 p) const;

  /// The most that the distance changes by over a meter.
  float steepest() const { return std::hypot(1.0f, taper_); }

 private:
  Vector3 start_;
  // Unit vectors, with the length of a limb along the last one.
  std::array<Vector3, 3> axes_;
  float length_;
  // Of the round shape in the stretched one, along each axis.
  Vector3 squeeze_;
  float radius_;
  // Change of the radius over a meter of the length.
  float taper_;
  float scale_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_SOLIDS_H_
