#ifndef NANOMMO_CLIENT_FIGURES_HAIR_H_
#define NANOMMO_CLIENT_FIGURES_HAIR_H_

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

#include <raylib.h>

#include "common/content/figures.pb.h"

namespace nanommo {

/// In head units from its middle, x to the figure's left, y up and z forward.
struct Grown {
  std::vector<Vector3> points;
  std::vector<Vector3> normals;
  std::vector<std::array<int, 3>> triangles;
  /// From 0 to 1, as a share of the hair's color.
  std::vector<float> shades;
  /// The lock that a triangle is on, or -1 for none.
  std::vector<int> locks;
};

/// body is the rest of the figure, as a distance that's negative inside.
Grown Grow(const figures::Locks& style,
           const std::function<float(Vector3)>& body);

/// The shades with light on a stretch of some of the locks. `way` picks which
/// locks, how high up and how much of them.
std::vector<float> Lit(const Grown& grown, uint32_t way);

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_HAIR_H_
