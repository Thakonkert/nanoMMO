#include "client/scenery/castle/shades.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include <raymath.h>

namespace nanommo {

namespace {

// Leaves the shape inside its mesh, whose far side is then in its own shade.
constexpr float kInside = 0.9f;

float Smooth(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

// Stones that are laid one by one have corners enough.
bool Broad(Stuff stuff) {
  return stuff == Stuff::kFlags || stuff == Stuff::kWood ||
         stuff == Stuff::kPlaster || stuff == Stuff::kAshlar ||
         stuff == Stuff::kCloth;
}

Masonry::Corner Middle(const Masonry::Corner& a, const Masonry::Corner& b) {
  const auto mean = [](unsigned char x, unsigned char y) {
    return static_cast<unsigned char>((x + y) / 2);
  };
  return {Vector3Scale(Vector3Add(a.at, b.at), 0.5f),
          Vector3Normalize(Vector3Add(a.normal, b.normal)),
          Vector2Scale(Vector2Add(a.uv, b.uv), 0.5f),
          {mean(a.tint.r, b.tint.r), mean(a.tint.g, b.tint.g),
           mean(a.tint.b, b.tint.b), a.tint.a}};
}

class Refiner {
 public:
  Refiner(Masonry& out, const LightAt& light) : out_(out), light_(light) {}

  struct Spot {
    Masonry::Corner corner;
    Vector2 light;
  };

  Spot Of(const Masonry::Corner& corner) const {
    return {corner, light_(corner.at, corner.normal)};
  }

  void Split(const Spot& a, const Spot& b, const Spot& c, Stuff stuff) {
    const std::array<const Spot*, 3> spots = {&a, &b, &c};
    std::array<bool, 3> bends{};
    for (std::size_t k = 0; k < 3 && !Sliver(a, b, c); ++k) {
      bends[k] = Bends(*spots[k], *spots[(k + 1) % 3]);
    }
    const auto split = std::ranges::count(bends, true);
    if (split == 0) {
      out_.Add(a.corner, b.corner, c.corner, stuff);
      return;
    }
    // Turned for its split edges to come first.
    std::size_t first = 0;
    while (!bends[first] || (split == 2 && bends[(first + 2) % 3])) {
      ++first;
    }
    const Spot& p = *spots[first];
    const Spot& q = *spots[(first + 1) % 3];
    const Spot& r = *spots[(first + 2) % 3];
    const Spot pq = Of(Middle(p.corner, q.corner));
    if (split == 1) {
      Split(p, pq, r, stuff);
      Split(pq, q, r, stuff);
      return;
    }
    const Spot qr = Of(Middle(q.corner, r.corner));
    Split(pq, q, qr, stuff);
    if (split == 2) {
      Split(p, pq, qr, stuff);
      Split(p, qr, r, stuff);
      return;
    }
    const Spot rp = Of(Middle(r.corner, p.corner));
    Split(p, pq, rp, stuff);
    Split(rp, qr, r, stuff);
    Split(pq, qr, rp, stuff);
  }

 private:
  // Beside a long edge that just stays whole, splitting would go on for good.
  static bool Sliver(const Spot& a, const Spot& b, const Spot& c) {
    constexpr float kThinnest = 0.08f;
    const Vector3 ab = Vector3Subtract(b.corner.at, a.corner.at);
    const Vector3 ac = Vector3Subtract(c.corner.at, a.corner.at);
    const float longest = std::max({Vector3Length(ab), Vector3Length(ac),
                                    Vector3Distance(b.corner.at, c.corner.at)});
    return Vector3Length(Vector3CrossProduct(ab, ac)) < kThinnest * longest;
  }

  bool Bends(const Spot& a, const Spot& b) const {
    constexpr float kShortest = 0.45f;
    constexpr float kShows = 0.07f;
    const float length = Vector3Distance(a.corner.at, b.corner.at);
    if (length < kShortest) {
      return false;
    }
    for (const float share : {0.5f, 0.25f, 0.75f}) {
      if (share != 0.5f && length < 1.0f) {
        break;
      }
      const Vector2 there =
          light_(Vector3Lerp(a.corner.at, b.corner.at, share),
                 Vector3Normalize(
                     Vector3Lerp(a.corner.normal, b.corner.normal, share)));
      const Vector2 drawn = Vector2Lerp(a.light, b.light, share);
      if (std::abs(there.x - drawn.x) > kShows ||
          std::abs(there.y - drawn.y) > kShows) {
        return true;
      }
    }
    return false;
  }

  Masonry& out_;
  const LightAt& light_;
};

}  // namespace

float Blocker::Around() const {
  return round ? half.x : std::hypot(half.x, half.z);
}

Vector3 Blocker::Closest(Vector3 at) const {
  const Vector3 off = Vector3Subtract(at, middle);
  const float y = std::clamp(off.y, -half.y, half.y);
  if (round) {
    const float out = std::hypot(off.x, off.z);
    const float share = out > half.x ? half.x / out : 1.0f;
    return Vector3Add(middle, {off.x * share, y, off.z * share});
  }
  return Vector3Add(middle, {std::clamp(off.x, -half.x, half.x), y,
                             std::clamp(off.z, -half.z, half.z)});
}

float Blocker::Off(Vector3 at) const {
  const Vector3 off = Vector3Subtract(at, middle);
  const float up = std::abs(off.y) - half.y;
  if (round) {
    const float out = std::hypot(off.x, off.z) - half.x;
    return std::min(std::max(out, up), 0.0f) +
           std::hypot(std::max(out, 0.0f), std::max(up, 0.0f));
  }
  const Vector3 out{std::abs(off.x) - half.x, up, std::abs(off.z) - half.z};
  return std::min(std::max({out.x, out.y, out.z}), 0.0f) +
         std::hypot(std::max(out.x, 0.0f), std::max(out.y, 0.0f),
                    std::max(out.z, 0.0f));
}

float Blocker::Deepest(Vector3 from, Vector3 way) const {
  float enters = -1e9f;
  float leaves = 1e9f;
  const auto between = [&](float off, float along, float reach) {
    if (std::abs(along) > 1e-4f) {
      const float middle = off / along;
      const float around = reach / std::abs(along);
      enters = std::max(enters, middle - around);
      leaves = std::min(leaves, middle + around);
    }
  };
  const Vector3 off = Vector3Subtract(middle, from);
  between(off.y, way.y, half.y);
  if (round) {
    const float flat = std::hypot(way.x, way.z);
    if (flat > 1e-4f) {
      const float past = (off.x * way.z - off.z * way.x) / flat;
      between((off.x * way.x + off.z * way.z) / flat, flat,
              std::sqrt(std::max(half.x * half.x - past * past, 0.0f)));
    }
  } else {
    between(off.x, way.x, half.x);
    between(off.z, way.z, half.z);
  }
  enters = std::clamp(enters, 0.0f, 1.0f);
  leaves = std::clamp(leaves, 0.0f, 1.0f);
  return (enters + leaves) / 2.0f;
}

Shadow::Shadow(Vector3 light, float wide, float reach,
               const std::vector<Blocker>& blockers)
    : light_(light), wide_(wide) {
  for (const Blocker& blocker : blockers) {
    const float x = blocker.middle.x - light.x;
    const float z = blocker.middle.z - light.z;
    const float far = std::hypot(x, z);
    const float around = blocker.Around() + 0.5f * wide;
    if (far - around > reach || blocker.Off(light) < 0.0f) {
      continue;
    }
    const float half = far > around ? std::asin(around / far) : PI;
    const float way = std::atan2(z, x);
    const int first = static_cast<int>(
        std::floor((way - half) / (2.0f * PI) * static_cast<float>(kWays)));
    const int last = static_cast<int>(
        std::floor((way + half) / (2.0f * PI) * static_cast<float>(kWays)));
    for (int k = first; k <= std::min(last, first + kWays - 1); ++k) {
      ways_[(k + 2 * kWays) % kWays].push_back(
          {blocker, far - around, blocker.Around()});
    }
  }
}

float Shadow::Reaches(Vector3 at) const {
  const Vector3 way = Vector3Subtract(light_, at);
  const float flat = std::hypot(way.x, way.z);
  const int turn = static_cast<int>(std::floor(
      std::atan2(-way.z, -way.x) / (2.0f * PI) * static_cast<float>(kWays)));
  float share = 1.0f;
  for (const auto& [blocker, from, around] : ways_[(turn + kWays) % kWays]) {
    const float x = blocker.middle.x - at.x;
    const float z = blocker.middle.z - at.z;
    if (flat < from ||
        std::abs(x * way.z - z * way.x) > (around + 0.5f * wide_) * flat) {
      continue;
    }
    // Where the way to the light is deepest in the shape, or closest to it, and
    // how much of the light's cone it covers there.
    const float t = std::clamp(blocker.Deepest(at, way), 0.02f, 1.0f);
    const float gap = blocker.Off(Vector3Add(at, Vector3Scale(way, t)));
    const float cone = std::max(0.5f * wide_ * t, 0.03f);
    if (gap >= cone || blocker.Off(at) < 0.0f) {
      continue;
    }
    share = std::min(share, Smooth(0.5f + 0.5f * gap / cone));
  }
  return share;
}

namespace {

void AddBlockers(const CastleFitting& fitting, std::vector<Blocker>& blockers) {
  const bool turned =
      fitting.facing == castle::EAST || fitting.facing == castle::WEST;
  const float x = kInside * (turned ? fitting.depth : fitting.width) / 2.0f;
  const float z = kInside * (turned ? fitting.width : fitting.depth) / 2.0f;
  const auto put = [&](float from, float to, float half_x, float half_z,
                       bool round) {
    blockers.push_back(
        {.middle = {fitting.x, fitting.y + (from + to) / 2.0f, fitting.z},
         .half = {half_x, (to - from) / 2.0f, half_z},
         .round = round});
  };
  const float tall = fitting.height;
  switch (fitting.kind) {
    case castle::Fitting::TABLE:
    case castle::Fitting::DESK:
    case castle::Fitting::BENCH:
      // Thick enough to cover the cone of a flame.
      put(0.35f * tall, tall - 0.02f, x, z, false);
      break;
    case castle::Fitting::SHELF:
    case castle::Fitting::THRONE:
      put(0.0f, 0.97f * tall, x, z, false);
      break;
    case castle::Fitting::BED:
      put(0.0f, 0.6f, x, z, false);
      break;
    case castle::Fitting::PILLAR:
      put(0.0f, tall, x, x, true);
      break;
    case castle::Fitting::BARREL:
    case castle::Fitting::GLOBE:
      put(0.0f, 0.95f * tall, x, x, true);
      break;
    case castle::Fitting::STATUE: {
      // A plinth and a figure that narrows to its hood.
      constexpr float kPlinth = 0.84f;
      const float size = (tall - kPlinth) / 2.28f;
      put(0.0f, kPlinth, x, z, false);
      put(kPlinth, kPlinth + 1.0f * size, 0.42f * size, 0.0f, true);
      put(kPlinth + 1.0f * size, kPlinth + 1.7f * size, 0.34f * size, 0.0f,
          true);
      put(kPlinth + 1.7f * size, kPlinth + 2.2f * size, 0.16f * size, 0.0f,
          true);
      break;
    }
    default:
      break;
  }
}

}  // namespace

std::vector<Blocker> BlockersOf(const CastlePlan& plan) {
  std::vector<Blocker> blockers;
  for (const CastleFitting& fitting : plan.fittings) {
    AddBlockers(fitting, blockers);
  }
  return blockers;
}

float Beside(const std::vector<Blocker>& blockers, Vector3 at, Vector3 normal) {
  constexpr float kReach = 1.2f;
  constexpr float kFades = 0.35f;
  constexpr float kMost = 0.62f;
  float left = 1.0f;
  for (const Blocker& blocker : blockers) {
    if (std::abs(at.x - blocker.middle.x) > kReach + blocker.Around() ||
        std::abs(at.z - blocker.middle.z) > kReach + blocker.Around()) {
      continue;
    }
    const Vector3 way = Vector3Subtract(blocker.Closest(at), at);
    const float off = Vector3Length(way);
    if (off > kReach) {
      continue;
    }
    // None on its own faces, which turn away from it.
    const bool under =
        normal.y > 0.9f && at.y < blocker.middle.y - blocker.half.y + 0.1f;
    const float turned =
        off > 1e-4f ? Vector3DotProduct(normal, way) / off : -1.0f;
    const float faces = under ? 1.0f : std::clamp(1.0f + turned, 0.0f, 1.0f);
    left = std::min(left, 1.0f - kMost * faces * std::exp(-off / kFades));
  }
  return left;
}

Masonry Refined(const Masonry& masonry, const LightAt& light) {
  Masonry out;
  Refiner refiner(out, light);
  for (int k = 0; k + 2 < masonry.corners(); k += 3) {
    const Masonry::Corner a = masonry.CornerAt(k);
    const Masonry::Corner b = masonry.CornerAt(k + 1);
    const Masonry::Corner c = masonry.CornerAt(k + 2);
    const Stuff stuff = masonry.StuffAt(k);
    if (Broad(stuff)) {
      refiner.Split(refiner.Of(a), refiner.Of(b), refiner.Of(c), stuff);
    } else {
      out.Add(a, b, c, stuff);
    }
  }
  return out;
}

}  // namespace nanommo
