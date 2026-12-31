#include "client/figures/barrier_shards.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

#include <raymath.h>

#include "client/figures/arts.h"

namespace nanommo {

namespace {

constexpr Vector3 kUp{0.0f, 1.0f, 0.0f};

// Meters from the collider's edge in to the middle of the shards.
constexpr float kInset = 0.55f;
// Meters inward per meter up.
constexpr float kLean = 0.2f;
// Coprime to kShards, so that neighbors break off apart from each other.
constexpr int kStride = 7;

// Shards standing at `left` of them.
bool Stands(int index, int left) {
  return index * kStride % BarrierShards::kShards < left;
}

// As shares of the barrier's height, and in [0, 1) per shard and use.
struct Shape {
  float angle;
  float tall;
  float wide;
};

float Dice(uint32_t id, int index, uint32_t use) {
  return Random(id, 0, static_cast<uint32_t>(index), use);
}

Shape ShapeOf(uint32_t id, int index) {
  constexpr float kStep =
      2.0f * std::numbers::pi_v<float> / BarrierShards::kShards;
  return {.angle = kStep * (static_cast<float>(index) +
                            0.4f * (Dice(id, index, 0) - 0.5f)),
          .tall = 0.65f + 0.45f * Dice(id, index, 1),
          .wide = 1.1f + 0.3f * Dice(id, index, 2)};
}

// The colors of a shard, paler toward its tip.
Color Foot(Color color) { return ColorBrightness(color, -0.12f); }
Color Tip(Color color) { return ColorLerp(color, WHITE, 0.55f); }

Vector3 Outward(float angle) {
  return {std::sin(angle), 0.0f, std::cos(angle)};
}

}  // namespace

int BarrierShards::Left(int health, int max_health) {
  if (health <= 0 || max_health <= 0) {
    return 0;
  }
  const float share =
      static_cast<float>(health) / static_cast<float>(max_health);
  return std::clamp(static_cast<int>(std::ceil(share * kShards)), 1, kShards);
}

void BarrierShards::Update(const std::vector<Figure>& figures, float seconds) {
  for (auto& [id, ring] : rings_) {
    ring.seen = false;
  }
  for (const Figure& figure : figures) {
    if (!figure.barrier) {
      continue;
    }
    const auto [found, fresh] = rings_.try_emplace(figure.id);
    Ring& ring = found->second;
    ring.middle = figure.position;
    ring.radius = figure.girth - kInset;
    ring.height = figure.height;
    ring.color = figure.color;
    ring.seen = true;
    const int left = figure.to == protocol::MOTION_DEAD
                         ? 0
                         : Left(figure.health, figure.max_health);
    for (int k = 0; k < kShards; ++k) {
      Shard& shard = ring.shards[k];
      shard.since += seconds;
      if (shard.stands != Stands(k, left)) {
        // One that comes into view is as it was before.
        shard = {.stands = !shard.stands, .since = fresh ? shard.since : 0.0f};
      }
    }
  }
  std::erase_if(rings_, [](const auto& entry) { return !entry.second.seen; });
}

void BarrierShards::Draw(Pieces& pieces) const {
  for (const auto& [id, ring] : rings_) {
    for (int k = 0; k < kShards; ++k) {
      if (ring.shards[k].stands) {
        DrawShard(ring, id, k, pieces);
      } else if (ring.shards[k].since < kFalls) {
        DrawSplinters(ring, id, k, pieces);
      }
    }
  }
}

void BarrierShards::DrawShard(const Ring& ring, uint32_t id, int index,
                              Pieces& pieces) {
  const Shape shape = ShapeOf(id, index);
  const Vector3 out = Outward(shape.angle);
  const float grown =
      Overshoot(std::min(ring.shards[index].since / kGrows, 1.0f));
  if (grown <= 0.0f) {
    return;
  }
  const float across =
      shape.wide * 2.0f * PI * ring.radius / static_cast<float>(kShards);
  pieces.Add(index % 2 == 0 ? Pieces::Shape::kCrystal : Pieces::Shape::kIcicle,
             Laid(Vector3Add(ring.middle, Vector3Scale(out, ring.radius)),
                  Vector3Add(out, Vector3Scale(kUp, kLean)), kUp,
                  {across, grown * shape.tall * ring.height, 0.6f * across}),
             Foot(ring.color), Tip(ring.color),
             {.glow = 0.16f, .gloss = 1.0f, .clear = 0.9f});
}

void BarrierShards::DrawSplinters(const Ring& ring, uint32_t id, int index,
                                  Pieces& pieces) {
  constexpr int kSplinters = 8;
  constexpr float kGravity = 9.8f;
  const Shape shape = ShapeOf(id, index);
  const Vector3 out = Outward(shape.angle);
  const float t = ring.shards[index].since;
  for (int k = 0; k < kSplinters; ++k) {
    const int one = index * kSplinters + k;
    const float along = (static_cast<float>(k) + 0.5f) / kSplinters;
    const float speed = 1.5f + 2.5f * Dice(id, one, 3);
    const float turn = 1.6f * (Dice(id, one, 4) - 0.5f);
    const Vector3 way = Outward(shape.angle + turn);
    const float from = along * shape.tall * ring.height;
    const float rise = 2.5f * Dice(id, one, 5);
    const Vector3 foot =
        Vector3Add(ring.middle, Vector3Scale(out, ring.radius));
    const Vector3 at{
        foot.x + speed * t * way.x,
        foot.y + std::max(from + rise * t - kGravity / 2.0f * t * t, 0.05f),
        foot.z + speed * t * way.z};
    const float size = 0.3f + 0.4f * Dice(id, one, 6);
    pieces.Add(
        Pieces::Shape::kShard,
        Tumbled(at, {Dice(id, one, 7), Dice(id, one, 8), Dice(id, one, 9)},
                6.0f * t, {size, 1.6f * size, size}),
        Foot(ring.color), Tip(ring.color),
        {.glow = 0.2f,
         .gloss = 1.0f,
         .left = 1.0f - t / kFalls,
         .clear = 0.8f});
  }
}

}  // namespace nanommo
