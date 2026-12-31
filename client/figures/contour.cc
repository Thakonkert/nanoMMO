#include "client/figures/contour.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <numbers>
#include <utility>
#include <vector>

#include <raymath.h>

#include "client/render/spread.h"

namespace nanommo {

namespace {

// Points along an edge of a block.
constexpr int kBlock = 4;

}  // namespace

Contour ContourOf(const std::function<float(Vector3)>& field, Vector3 low,
                  Vector3 high, float cell) {
  const Vector3 size = Vector3Scale(Vector3Subtract(high, low), 1.0f / cell);
  const int nx = static_cast<int>(size.x) + 2;
  const int ny = static_cast<int>(size.y) + 2;
  const int nz = static_cast<int>(size.z) + 2;
  const auto place = [&](float x, float y, float z) {
    return Vector3Add(low, {x * cell, y * cell, z * cell});
  };

  std::vector<float> values(static_cast<std::size_t>(nx) * ny * nz);
  const auto sample = [&](int left, int bottom, int back) {
    constexpr float kMiddle = 0.5f * (kBlock - 1);
    const float reach = kMiddle * std::numbers::sqrt3_v<float> * cell;
    const float middle =
        field(place(left + kMiddle, bottom + kMiddle, back + kMiddle));
    const bool far = std::abs(middle) > reach;
    for (int z = back; z < std::min(back + kBlock, nz); ++z) {
      for (int y = bottom; y < std::min(bottom + kBlock, ny); ++y) {
        for (int x = left; x < std::min(left + kBlock, nx); ++x) {
          values[x + nx * (y + ny * z)] = far ? middle : field(place(x, y, z));
        }
      }
    }
  };
  Spread((nz + kBlock - 1) / kBlock, [&](int layer) {
    for (int bottom = 0; bottom < ny; bottom += kBlock) {
      for (int left = 0; left < nx; left += kBlock) {
        sample(left, bottom, layer * kBlock);
      }
    }
  });

  Contour contour;
  std::vector<int> corner(values.size(), -1);
  const auto in_cell = [&](int i) {
    if (corner[i] < 0) {
      corner[i] = static_cast<int>(contour.points.size());
      const int layer = i / (nx * ny);
      contour.points.push_back(
          place(i % nx + 0.5f, i / nx % ny + 0.5f, layer + 0.5f));
    }
    return static_cast<unsigned int>(corner[i]);
  };
  const std::array<int, 3> stride = {1, nx, nx * ny};
  for (int i = 0; i + stride[2] < std::ssize(values); ++i) {
    const bool inside = values[i] < 0.0f;
    for (int axis = 0; axis < 3; ++axis) {
      if (inside == (values[i + stride[axis]] < 0.0f)) {
        continue;
      }
      int u = stride[(axis + 1) % 3];
      int v = stride[(axis + 2) % 3];
      if (!inside) {
        std::swap(u, v);
      }
      const unsigned int a = in_cell(i);
      const unsigned int c = in_cell(i - u - v);
      contour.faces.insert(contour.faces.end(),
                           {a, in_cell(i - u), c, a, c, in_cell(i - v)});
    }
  }
  return contour;
}

}  // namespace nanommo
