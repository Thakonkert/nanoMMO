#include "client/figures/hair.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <utility>
#include <vector>

#include <meshoptimizer.h>
#include <raymath.h>

#include "client/render/spread.h"

namespace nanommo {

namespace {

constexpr float kPi = std::numbers::pi_v<float>;

// In head units, with kCoarse cells to a coarse one.
constexpr float kCell = 0.03f;
constexpr int kCoarse = 4;
constexpr Vector3 kLow = {-1.8f, -2.6f, -1.8f};
constexpr Vector3 kHigh = {1.8f, 1.6f, 1.7f};

float Saturate(float x) { return std::clamp(x, 0.0f, 1.0f); }

float Smooth(float from, float to, float x) {
  const float t = Saturate((x - from) / (to - from));
  return t * t * (3.0f - 2.0f * t);
}

uint32_t Mixed(uint32_t x) {
  x ^= x >> 16U;
  x *= 0x7feb352dU;
  x ^= x >> 15U;
  x *= 0x846ca68bU;
  x ^= x >> 16U;
  return x;
}

// In [0, 1), the same for the same point and seed.
float Hashed(Vector3 p, uint32_t seed) {
  auto quantized = [](float v) {
    return static_cast<uint32_t>(
        static_cast<int32_t>(std::lround(v * 4096.0f)));
  };
  const uint32_t h = Mixed(
      quantized(p.x) ^ Mixed(quantized(p.y) ^ Mixed(quantized(p.z) ^ seed)));
  return static_cast<float>(h & 0xFFFFFFU) / static_cast<float>(0x1000000U);
}

// Signed distances, negative inside.
float Ellipsoid(Vector3 p, Vector3 radii) {
  const float k0 = Vector3Length(Vector3Divide(p, radii));
  const float k1 =
      Vector3Length(Vector3Divide(p, Vector3Multiply(radii, radii)));
  return k1 > 0.0f ? k0 * (k0 - 1.0f) / k1
                   : -std::min({radii.x, radii.y, radii.z});
}

float SmoothMin(float a, float b, float k) {
  const float h = std::max(k - std::fabs(a - b), 0.0f) / k;
  return std::min(a, b) - h * h * k * 0.25f;
}
float SmoothMax(float a, float b, float k) { return -SmoothMin(-a, -b, k); }

template <typename Field>
Vector3 Gradient(const Field& f, Vector3 p) {
  constexpr float kStep = 0.005f;
  return Vector3Normalize(
      {f({p.x + kStep, p.y, p.z}) - f({p.x - kStep, p.y, p.z}),
       f({p.x, p.y + kStep, p.z}) - f({p.x, p.y - kStep, p.z}),
       f({p.x, p.y, p.z + kStep}) - f({p.x, p.y, p.z - kStep})});
}

template <typename Field>
Vector3 Project(const Field& f, Vector3 way) {
  float inside = 0.02f;
  float outside = inside;
  while (outside < 4.0f && f(Vector3Scale(way, outside)) < 0.0f) {
    inside = outside;
    outside += 0.02f;
  }
  for (int i = 0; i < 24; ++i) {
    const float middle = 0.5f * (inside + outside);
    (f(Vector3Scale(way, middle)) < 0.0f ? inside : outside) = middle;
  }
  return Vector3Scale(way, 0.5f * (inside + outside));
}

float Round(float round, float front, float temple, float side, float back) {
  if (round < 0.25f) {
    return Lerp(front, temple, Smooth(0.08f, 0.25f, round));
  }
  if (round < 0.5f) {
    return Lerp(temple, side, Smooth(0.25f, 0.5f, round));
  }
  return Lerp(side, back, Smooth(0.5f, 0.9f, round));
}

float RoundOf(Vector3 p) { return std::fabs(std::atan2(p.x, p.z)) / kPi; }

struct Lock {
  std::vector<Vector3> path;
  std::vector<Vector3> side;
  std::vector<Vector3> out;
  std::vector<float> width;
  std::vector<float> thickness;
  Vector3 low{};
  Vector3 high{};
};

// A lock between two steps of its path. A value and its change along the way
// are read together.
struct Piece {
  Piece(const Lock& lock, size_t i, int of)
      : from(lock.path[i]),
        way(Vector3Subtract(lock.path[i + 1], from)),
        along(Vector3Normalize(way)),
        side(lock.side[i]),
        sides(Vector3Subtract(lock.side[i + 1], side)),
        out(lock.out[i]),
        outs(Vector3Subtract(lock.out[i + 1], out)),
        width(lock.width[i]),
        widths(lock.width[i + 1] - width),
        thickness(lock.thickness[i]),
        thicknesses(lock.thickness[i + 1] - thickness),
        inverse(1.0f / Vector3DotProduct(way, way)),
        lock(of) {}

  Vector3 from;
  Vector3 way;
  Vector3 along;
  Vector3 side;
  Vector3 sides;
  Vector3 out;
  Vector3 outs;
  float width;
  float widths;
  float thickness;
  float thicknesses;
  float inverse;
  int lock;
};

float PieceDistance(const Piece& piece, Vector3 p) {
  const Vector3 off = Vector3Subtract(p, piece.from);
  const float h = Saturate(Vector3DotProduct(off, piece.way) * piece.inverse);
  const Vector3 d = Vector3Subtract(off, Vector3Scale(piece.way, h));
  const float w = piece.width + piece.widths * h;
  const float t = piece.thickness + piece.thicknesses * h;
  const float r = std::min(w, t);
  const Vector3 e = {
      (Vector3DotProduct(d, piece.side) +
       h * Vector3DotProduct(d, piece.sides)) *
          (r / w),
      (Vector3DotProduct(d, piece.out) + h * Vector3DotProduct(d, piece.outs)) *
          (r / t),
      Vector3DotProduct(d, piece.along)};
  return Vector3Length(e) - r;
}

float LockDistance(const Lock& lock, Vector3 p) {
  float best = 1e9f;
  for (size_t i = 0; i + 1 < lock.path.size(); ++i) {
    best = std::min(best, PieceDistance(Piece(lock, i, 0), p));
  }
  return best;
}

class Pieces {
 public:
  static constexpr float kBox = kCell * kCoarse;

  explicit Pieces(const std::vector<Lock>& locks) {
    for (int a = 0; a < 3; ++a) {
      size_[a] =
          static_cast<int>(std::ceil((At(kHigh, a) - At(kLow, a)) / kBox)) + 1;
    }
    boxes_.resize(static_cast<size_t>(size_[0]) * size_[1] * size_[2]);
    for (size_t l = 0; l < locks.size(); ++l) {
      const Lock& lock = locks[l];
      for (size_t i = 0; i + 1 < lock.path.size(); ++i) {
        const float pad = std::max({lock.width[i], lock.thickness[i],
                                    lock.width[i + 1], lock.thickness[i + 1]}) +
                          0.1f;
        const Vector3 low = Vector3Subtract(
            Vector3Min(lock.path[i], lock.path[i + 1]), {pad, pad, pad});
        const Vector3 high = Vector3Add(
            Vector3Max(lock.path[i], lock.path[i + 1]), {pad, pad, pad});
        const auto [i0, j0, k0] = BoxOf(low);
        const auto [i1, j1, k1] = BoxOf(high);
        const Piece piece(lock, i, static_cast<int>(l));
        for (int k = k0; k <= k1; ++k) {
          for (int j = j0; j <= j1; ++j) {
            for (int b = i0; b <= i1; ++b) {
              // From the middle, a corner is 0.87 of a side away. Further than
              // kBox from it all, a piece changes neither the surface nor
              // which cubes the grid keeps.
              if (PieceDistance(piece, MiddleOf(b, j, k)) < 1.9f * kBox) {
                boxes_[Index(b, j, k)].push_back(piece);
              }
            }
          }
        }
      }
    }
  }

  // The lock is -1 for none near.
  struct Near {
    int lock = -1;
    float first = 1e9f;
    float second = 1e9f;
  };

  float Join(float d, Vector3 p, float k, Near* near = nullptr) const {
    const auto [i, j, kk] = BoxOf(p);
    int lock = -1;
    float best = 1e9f;
    auto done = [&] {
      if (lock < 0) {
        return;
      }
      d = SmoothMin(d, best, k);
      if (near != nullptr) {
        if (best < near->first) {
          near->second = near->first;
          near->first = best;
          near->lock = lock;
        } else if (best < near->second) {
          near->second = best;
        }
      }
    };
    for (const Piece& piece : boxes_[Index(i, j, kk)]) {
      if (piece.lock != lock) {
        done();
        lock = piece.lock;
        best = 1e9f;
      }
      best = std::min(best, PieceDistance(piece, p));
    }
    done();
    return d;
  }

 private:
  static float At(Vector3 v, int a) {
    return a == 0 ? v.x : a == 1 ? v.y : v.z;
  }

  std::array<int, 3> BoxOf(Vector3 p) const {
    std::array<int, 3> box{};
    for (int a = 0; a < 3; ++a) {
      box[a] = std::clamp(
          static_cast<int>(std::floor((At(p, a) - At(kLow, a)) / kBox)), 0,
          size_[a] - 1);
    }
    return box;
  }

  static Vector3 MiddleOf(int i, int j, int k) {
    return {kLow.x + (static_cast<float>(i) + 0.5f) * kBox,
            kLow.y + (static_cast<float>(j) + 0.5f) * kBox,
            kLow.z + (static_cast<float>(k) + 0.5f) * kBox};
  }

  size_t Index(int i, int j, int k) const {
    return (static_cast<size_t>(k) * size_[1] + j) * size_[0] + i;
  }

  std::array<int, 3> size_{};
  std::vector<std::vector<Piece>> boxes_;
};

bool InBox(const Lock& lock, Vector3 p) {
  return p.x >= lock.low.x && p.y >= lock.low.y && p.z >= lock.low.z &&
         p.x <= lock.high.x && p.y <= lock.high.y && p.z <= lock.high.z;
}

Lock Shaped(std::vector<Vector3> path, float width, float thickness,
            float taper) {
  std::vector<float> at(path.size(), 0.0f);
  for (size_t i = 1; i < path.size(); ++i) {
    at[i] = at[i - 1] + Vector3Distance(path[i], path[i - 1]);
  }
  Lock lock;
  lock.low = lock.high = path[0];
  for (size_t i = 0; i < path.size(); ++i) {
    const float t = at[i] / at.back();
    const Vector3 along = Vector3Normalize(Vector3Subtract(
        path[std::min(i + 1, path.size() - 1)], path[i > 0 ? i - 1 : 0]));
    const Vector3 axis = {0.0f, std::clamp(path[i].y, -2.5f, 0.0f), -0.1f};
    Vector3 out = Vector3Subtract(path[i], axis);
    out = Vector3Subtract(out,
                          Vector3Scale(along, Vector3DotProduct(out, along)));
    out = Vector3Length(out) < 1e-3f ? Vector3{0.0f, 0.0f, 1.0f}
                                     : Vector3Normalize(out);
    lock.out.push_back(out);
    lock.side.push_back(Vector3CrossProduct(along, out));
    lock.width.push_back(
        std::max(0.008f, width * std::pow(1.0f - t, taper) *
                             (1.0f + 0.25f * std::sin(kPi * t))));
    lock.thickness.push_back(
        std::max(0.012f, thickness * Lerp(0.25f, 1.0f, Smooth(0.0f, 0.3f, t)) *
                             std::sqrt(1.0f - t)));
    lock.low = Vector3Min(lock.low, path[i]);
    lock.high = Vector3Max(lock.high, path[i]);
  }
  const float pad = width * 1.3f + 0.12f;
  lock.low = Vector3Subtract(lock.low, {pad, pad, pad});
  lock.high = Vector3Add(lock.high, {pad, pad, pad});
  lock.path = std::move(path);
  return lock;
}

// Roots spread evenly above the hairline, and paths fall from the crown.
template <typename Scalp, typename Solid>
std::vector<Lock> Locks(const figures::Locks& style, const Scalp& scalp,
                        const Solid& solid) {
  constexpr Vector3 kCrown = {0.0f, 1.2f, -0.15f};
  constexpr float kStep = 0.06f;
  std::vector<Lock> locks;
  const float golden = kPi * (3.0f - std::sqrt(5.0f));
  const int roots = static_cast<int>(style.roots());
  for (int r = 0; r < roots; ++r) {
    const float y = 1.0f - 2.0f * (static_cast<float>(r) + 0.5f) /
                               static_cast<float>(roots);
    const float across = std::sqrt(1.0f - y * y);
    const float turn = golden * static_cast<float>(r);
    const Vector3 root =
        Project(scalp, {std::cos(turn) * across, y, std::sin(turn) * across});
    const float round = RoundOf(root);
    if (root.y < Round(round, style.line_front(), style.line_temple(),
                       style.line_side(), style.line_back()) +
                     0.15f) {
      continue;
    }
    const float end = Round(round, style.end_front(), style.end_temple(),
                            style.end_side(), style.end_back());
    const Vector3 normal = Gradient(scalp, root);
    Vector3 away = Vector3Subtract(root, kCrown);
    away = Vector3Subtract(
        away, Vector3Scale(normal, Vector3DotProduct(away, normal)));
    if (Vector3Length(away) < 1e-3f) {
      away = {0.0f, 0.0f, 1.0f};
    }
    Vector3 heading = Vector3Normalize(
        Vector3Add(Vector3Normalize(away), Vector3Scale(normal, style.lift())));
    std::vector<Vector3> path = {
        Vector3Subtract(root, Vector3Scale(normal, 0.06f))};
    Vector3 p = root;
    float length = 0.0f;
    const float clearance = style.thickness() * 0.8f;
    for (int i = 0; i < 120; ++i) {
      Vector3 outward = {p.x, 0.0f, p.z + 0.1f};
      outward = Vector3Length(outward) > 1e-3f ? Vector3Normalize(outward)
                                               : Vector3Zero();
      heading = Vector3Normalize(Vector3Add(
          Vector3Add(heading, {0.0f, -style.gravity(), 0.0f}),
          Vector3Scale(outward, style.flare() * Smooth(0.0f, -1.0f, p.y))));
      Vector3 next = Vector3Add(p, Vector3Scale(heading, kStep));
      for (int push = 0; push < 3; ++push) {
        const float d = solid(next);
        if (d < clearance) {
          next = Vector3Subtract(
              next, Vector3Scale(Gradient(solid, next), d - clearance));
          continue;
        }
        const float over = scalp(next);
        const Vector3 g = Gradient(scalp, next);
        if (g.y <= style.hug() || over > clearance + 0.3f || over < clearance) {
          break;
        }
        next = Vector3Subtract(next, Vector3Scale(g, over - clearance));
      }
      heading = Vector3Normalize(Vector3Subtract(next, p));
      length += Vector3Distance(next, p);
      p = next;
      path.push_back(p);
      if (p.y < end && length > style.min_length()) {
        break;
      }
    }
    if (path.size() < 4) {
      continue;
    }
    const float width = style.width() * Lerp(0.8f, 1.2f, Hashed(root, 7));
    locks.push_back(
        Shaped(std::move(path), width, style.thickness(), style.taper()));
  }
  return locks;
}

Lock Tail(const figures::Locks& style) {
  std::vector<Vector3> path;
  const float top = 0.25f;
  const int steps = 12;
  for (int i = 0; i <= steps; ++i) {
    const float t = static_cast<float>(i) / steps;
    const float fall = t * style.tail();
    path.push_back(
        {0.0f, top - fall,
         -1.05f - style.volume() - 0.25f * std::sin(t * kPi * 0.6f)});
  }
  Lock lock = Shaped(std::move(path), 0.16f, 0.16f, 0.0f);
  for (size_t i = 0; i < lock.width.size(); ++i) {
    const float t = static_cast<float>(i) / static_cast<float>(steps);
    const float r = 0.25f * Lerp(0.7f, 1.0f, Smooth(0.0f, 0.3f, t)) *
                    (1.0f - 0.55f * Smooth(0.45f, 1.0f, t));
    lock.width[i] = r;
    lock.thickness[i] = r;
  }
  return lock;
}

// Surface nets, with a corner in each cell the surface crosses.
struct Surface {
  std::vector<Vector3> points;
  std::vector<unsigned int> indices;
};

// A field on a grid of kCell, worked out near its surface alone.
//
//   step 4   at each corner, for the cubes with one near the surface
//   step 2   at the corners of their eighths, for those near it
//   step 1   at the corners of the eighths of those, for the cells across it
class Grid {
 public:
  struct Cell {
    int i;
    int j;
    int k;
  };

  template <typename Field>
  explicit Grid(const Field& f)
      : nx_(Along(kLow.x, kHigh.x)),
        ny_(Along(kLow.y, kHigh.y)),
        nz_(Along(kLow.z, kHigh.z)),
        values_(static_cast<size_t>(nx_) * ny_ * nz_, kUnknown) {
    for (int k = 0; k < nz_; k += kCoarse) {
      for (int j = 0; j < ny_; j += kCoarse) {
        for (int i = 0; i < nx_; i += kCoarse) {
          if (i + 1 < nx_ && j + 1 < ny_ && k + 1 < nz_) {
            cells_.push_back({i, j, k});
          }
          Ask({i, j, k});
        }
      }
    }
    Answer(f);
    Keep(kCoarse);
    for (int step = kCoarse / 2; step > 0; step /= 2) {
      std::vector<Cell> eighths;
      eighths.reserve(8 * cells_.size());
      for (const Cell& cell : cells_) {
        for (int c = 0; c < 8; ++c) {
          eighths.push_back(CornerOf(cell, c, step));
        }
      }
      cells_ = std::move(eighths);
      for (const Cell& cell : cells_) {
        for (int c = 0; c < 8; ++c) {
          Ask(CornerOf(cell, c, step));
        }
      }
      Answer(f);
      Keep(step);
    }
  }

  // The corners as bits, x first.
  static Cell CornerOf(const Cell& cell, int corner, int step = 1) {
    return {cell.i + step * (corner & 1), cell.j + step * ((corner >> 1) & 1),
            cell.k + step * ((corner >> 2) & 1)};
  }

  static Vector3 PlaceOf(const Cell& cell) {
    return {kLow.x + static_cast<float>(cell.i) * kCell,
            kLow.y + static_cast<float>(cell.j) * kCell,
            kLow.z + static_cast<float>(cell.k) * kCell};
  }

  std::size_t size() const { return values_.size(); }

  std::size_t IndexOf(const Cell& cell) const {
    return (static_cast<size_t>(cell.k) * ny_ + cell.j) * nx_ + cell.i;
  }

  float At(const Cell& cell) const { return values_[IndexOf(cell)]; }

  // Those that the surface goes through.
  const std::vector<Cell>& cells() const { return cells_; }

 private:
  static constexpr float kUnknown = 1e9f;
  static constexpr float kAsked = 2e9f;

  static int Along(float low, float high) {
    return static_cast<int>(std::ceil((high - low) / kCell / kCoarse)) *
               kCoarse +
           1;
  }

  void Ask(const Cell& corner) {
    float& value = values_[IndexOf(corner)];
    if (value == kUnknown) {
      value = kAsked;
      asked_.push_back(corner);
    }
  }

  template <typename Field>
  void Answer(const Field& f) {
    constexpr int kEach = 512;
    const int count = static_cast<int>(asked_.size());
    Spread((count + kEach - 1) / kEach, [&](int part) {
      const int end = std::min(count, (part + 1) * kEach);
      for (int n = part * kEach; n < end; ++n) {
        values_[IndexOf(asked_[n])] = f(PlaceOf(asked_[n]));
      }
    });
    asked_.clear();
  }

  // Lets go of the cubes that the surface isn't in.
  void Keep(int step) {
    // The field changes by no more than the distance moved.
    const float near = 0.9f * kCell * static_cast<float>(step);
    std::erase_if(cells_, [&](const Cell& cell) {
      int inside = 0;
      for (int c = 0; c < 8; ++c) {
        const float value = At(CornerOf(cell, c, step));
        if (step > 1 && std::fabs(value) < near) {
          return false;
        }
        inside += value < 0.0f ? 1 : 0;
      }
      return inside == 0 || inside == 8;
    });
  }

  int nx_;
  int ny_;
  int nz_;
  std::vector<float> values_;
  std::vector<Cell> cells_;
  std::vector<Cell> asked_;
};

template <typename Field>
Surface Nets(const Field& f) {
  const Grid grid(f);
  Surface s;
  s.points.reserve(grid.cells().size());
  std::vector<int> corner(grid.size(), -1);
  constexpr int kEdges[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7},
                                 {0, 2}, {1, 3}, {4, 6}, {5, 7},
                                 {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  for (const Grid::Cell& cell : grid.cells()) {
    float v[8];
    Vector3 c[8];
    for (int b = 0; b < 8; ++b) {
      const Grid::Cell at = Grid::CornerOf(cell, b);
      v[b] = grid.At(at);
      c[b] = Grid::PlaceOf(at);
    }
    Vector3 sum = Vector3Zero();
    int count = 0;
    for (const auto& e : kEdges) {
      if ((v[e[0]] < 0.0f) == (v[e[1]] < 0.0f)) {
        continue;
      }
      sum = Vector3Add(
          sum, Vector3Lerp(c[e[0]], c[e[1]], v[e[0]] / (v[e[0]] - v[e[1]])));
      ++count;
    }
    corner[grid.IndexOf(cell)] = static_cast<int>(s.points.size());
    s.points.push_back(Vector3Scale(sum, 1.0f / static_cast<float>(count)));
  }
  auto quad = [&](const std::array<Grid::Cell, 4>& around, bool flip) {
    std::array<int, 4> q{};
    for (size_t n = 0; n < 4; ++n) {
      q[n] = corner[grid.IndexOf(around[n])];
      if (q[n] < 0) {
        return;
      }
    }
    const int o = (Mixed(static_cast<uint32_t>(q[0]) * 7919U +
                         static_cast<uint32_t>(q[2])) &
                   1U) != 0U
                      ? 1
                      : 0;
    const auto at = [&](int n) {
      return static_cast<unsigned int>(q[(n + o) % 4]);
    };
    if (flip) {
      s.indices.insert(s.indices.end(),
                       {at(0), at(2), at(1), at(0), at(3), at(2)});
    } else {
      s.indices.insert(s.indices.end(),
                       {at(0), at(1), at(2), at(0), at(2), at(3)});
    }
  };
  // The edges that go from the first corner of a cell along x, y and z, each
  // with the four cells around it.
  for (const auto& cell : grid.cells()) {
    const auto& [i, j, k] = cell;
    if (i < 1 || j < 1 || k < 1) {
      continue;
    }
    const bool in = grid.At(cell) < 0.0f;
    if (in != (grid.At({i + 1, j, k}) < 0.0f)) {
      quad({{{i, j - 1, k - 1}, {i, j, k - 1}, {i, j, k}, {i, j - 1, k}}}, !in);
    }
    if (in != (grid.At({i, j + 1, k}) < 0.0f)) {
      quad({{{i - 1, j, k - 1}, {i - 1, j, k}, {i, j, k}, {i, j, k - 1}}}, !in);
    }
    if (in != (grid.At({i, j, k + 1}) < 0.0f)) {
      quad({{{i - 1, j - 1, k}, {i, j - 1, k}, {i, j, k}, {i - 1, j, k}}}, !in);
    }
  }
  return s;
}

}  // namespace

Grown Grow(const figures::Locks& style,
           const std::function<float(Vector3)>& body) {
  const float volume = style.volume();
  auto head = [](Vector3 p) { return Vector3Length(p) - 1.0f; };
  auto scalp = [&](Vector3 p) {
    return head(p) - volume - 0.05f * Smooth(0.3f, 1.0f, p.y);
  };
  auto solid = [&](Vector3 p) {
    return std::min({scalp(p) + 0.02f, body(p),
                     Ellipsoid(Vector3Subtract(p, {0.0f, -0.35f, 0.75f}),
                               {0.75f, 0.62f, 0.55f})});
  };
  const std::vector<Lock> locks =
      style.bald() ? std::vector<Lock>{} : Locks(style, scalp, solid);
  const Pieces pieces(locks);
  const bool tail = style.tail() > 0.0f;
  const Lock tied = tail ? Tail(style) : Lock{};
  const float thickness = style.thickness();
  const float highest = std::max({style.line_front(), style.line_temple(),
                                  style.line_side(), style.line_back()});
  auto hair = [&](Vector3 p) {
    float d = 1e9f;
    if (!style.bald()) {
      constexpr float kBlend = 0.05f;
      d = scalp(p) - thickness * 0.7f;
      // Above its highest part, the line has no say.
      if (d < highest - p.y + kBlend) {
        const float line =
            Round(RoundOf(p), style.line_front(), style.line_temple(),
                  style.line_side(), style.line_back());
        d = SmoothMax(d, line - p.y, kBlend);
      }
      d = pieces.Join(d, p, 0.06f);
    }
    if (tail && InBox(tied, p)) {
      d = SmoothMin(d, LockDistance(tied, p), 0.1f);
      d = std::min(d, Ellipsoid(Vector3Subtract(p, tied.path[1]),
                                {0.17f, 0.17f, 0.14f}));
    }
    if (style.beard() > 0.0f) {
      const float shell = head(p) - style.beard();
      const float frontal = p.z / std::max(Vector3Length(p), 1e-3f);
      const float below =
          p.y - Lerp(-0.1f, -0.62f, Smooth(0.15f, 0.75f, frontal));
      const float front = -0.15f - p.z;
      float beard = SmoothMax(shell, SmoothMax(below, front, 0.1f), 0.08f);
      beard = SmoothMin(beard,
                        Ellipsoid(Vector3Subtract(p, {0.0f, -0.82f, 0.48f}),
                                  {0.38f, 0.32f, 0.3f}),
                        0.12f);
      d = std::min(d, beard);
    }
    return d;
  };
  const Surface surface = Nets(hair);
  std::vector<unsigned int> fewer = surface.indices;
  const size_t wanted =
      static_cast<size_t>(style.triangles() > 0 ? style.triangles() : 1200U) *
      3U;
  if (wanted < fewer.size()) {
    float error = 0.0f;
    fewer.resize(meshopt_simplify(fewer.data(), surface.indices.data(),
                                  surface.indices.size(), &surface.points[0].x,
                                  surface.points.size(), sizeof(Vector3),
                                  wanted, 0.05f, 0, &error));
  }
  Grown grown;
  std::vector<int> kept(surface.points.size(), -1);
  for (unsigned int& corner : fewer) {
    if (kept[corner] < 0) {
      kept[corner] = static_cast<int>(grown.points.size());
      grown.points.push_back(surface.points[corner]);
    }
    corner = static_cast<unsigned int>(kept[corner]);
  }
  grown.normals.resize(grown.points.size());
  Spread(static_cast<int>(grown.points.size()), [&](int i) {
    Vector3& p = grown.points[i];
    // Onto the surface by part of a cell at a time, which keeps thin tips from
    // folding over. Just for the points that are left, as few of them are.
    for (int step = 0; step < 2; ++step) {
      const float d = std::clamp(hair(p), -0.4f * kCell, 0.4f * kCell);
      p = Vector3Subtract(p, Vector3Scale(Gradient(hair, p), d));
    }
    grown.normals[i] = Gradient(hair, p);
    p = Vector3Add(
        p, Vector3Scale(grown.normals[i], (Hashed(p, 21) - 0.5f) * 0.02f));
  });
  const int count = static_cast<int>(fewer.size() / 3);
  grown.triangles.resize(count);
  grown.shades.resize(count);
  grown.locks.resize(count, -1);
  Spread(count, [&](int i) {
    std::array<int, 3> t = {static_cast<int>(fewer[3 * i]),
                            static_cast<int>(fewer[3 * i + 1]),
                            static_cast<int>(fewer[3 * i + 2])};
    const Vector3 a = grown.points[t[0]];
    const Vector3 b = grown.points[t[1]];
    const Vector3 c = grown.points[t[2]];
    const Vector3 middle =
        Vector3Scale(Vector3Add(Vector3Add(a, b), c), 1.0f / 3.0f);
    // Facing out, where folding at a thin tip turned it in.
    if (Vector3DotProduct(
            Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a)),
            Gradient(hair, middle)) < 0.0f) {
      std::swap(t[1], t[2]);
    }
    grown.triangles[i] = t;
    const float deep = Smooth(0.0f, 0.18f, scalp(middle));
    Pieces::Near near;
    pieces.Join(0.0f, middle, 0.06f, &near);
    float shade = 1.0f;
    if (near.lock >= 0 && near.first < 0.06f) {
      grown.locks[i] = near.lock;
      shade = Lerp(0.84f, 1.0f,
                   Hashed({static_cast<float>(near.lock), 0.0f, 0.0f}, 13));
      shade *= Lerp(0.75f, 1.0f, Smooth(0.0f, 0.04f, near.second - near.first));
    }
    grown.shades[i] = shade * Lerp(0.8f, 1.0f, deep);
  });
  return grown;
}

std::vector<float> Lit(const Grown& grown, uint32_t way) {
  // Shares of the hair's color out of the light, and of the locks in it.
  constexpr float kUnlit = 0.86f;
  constexpr float kOften = 0.5f;
  // What's left of the shades a lock has along it, for it to be one color.
  constexpr float kKept = 0.45f;
  std::vector<float> shades = grown.shades;
  for (size_t i = 0; i < shades.size(); ++i) {
    float light = 0.0f;
    if (grown.locks[i] >= 0) {
      const Vector3 lock = {static_cast<float>(grown.locks[i]),
                            static_cast<float>(way), 0.0f};
      const auto& [a, b, c] = grown.triangles[i];
      const Vector3 middle = Vector3Normalize(Vector3Add(
          Vector3Add(grown.points[a], grown.points[b]), grown.points[c]));
      const float height = Lerp(0.2f, 0.8f, Hashed(lock, 32));
      const float reach = Lerp(0.2f, 0.5f, Hashed(lock, 33));
      if (Hashed(lock, 31) < kOften) {
        light = Smooth(reach, 0.6f * reach, std::fabs(middle.y - height));
      }
    }
    shades[i] = Lerp(1.0f, shades[i], kKept) * Lerp(kUnlit, 1.0f, light);
  }
  return shades;
}

}  // namespace nanommo
