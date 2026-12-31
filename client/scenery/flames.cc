#include "client/scenery/flames.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <vector>

#include <raymath.h>
#include <rlgl.h>

#include "client/figures/strokes.h"

namespace nanommo {

void Fires::Start(const Camera3D& camera, float clock, bool over_outlines) {
  const Vector3 ahead = Vector3Subtract(camera.target, camera.position);
  strokes_.Clear();
  right_ = Vector3Normalize({-ahead.z, 0.0f, ahead.x});
  toward_ = Vector3Normalize(Vector3Negate(ahead));
  clock_ = clock;
  over_outlines_ = over_outlines;
}

void Fires::Add(const Flame& flame) {
  constexpr int kSteps = 12;
  // Of the noise in a second, up the flame. A small one has finer noise.
  constexpr float kRises = 2.2f;
  constexpr float kLeastTall = 0.8f;
  // The highest tongues of a wide fire end below the top of its strip.
  constexpr float kStrip = 1.4f;
  if (flame.left <= 0.0f || flame.tall <= 0.0f) {
    return;
  }
  const bool candle = flame.wide <= 0.0f;
  const float phase = 1.7f * flame.at.x + 2.3f * flame.at.z;
  const float seed = 0.618f * phase - std::floor(0.618f * phase);
  const float tall = flame.tall * (candle ? 1.0f : kStrip) *
                     (0.94f + 0.06f * std::sin(5.3f * clock_ + 2.0f * phase));
  const float wide = candle ? 0.22f * tall : 1.1f * flame.wide;
  const float top = candle ? 0.0f : 0.42f;
  const float bend = 0.1f * tall * std::sin(2.3f * clock_ + phase);
  const float noise = 1.05f * std::max(tall, kLeastTall);
  std::array<Strokes::Rib, kSteps + 1> ribs;
  for (int i = 0; i <= kSteps; ++i) {
    const float up = static_cast<float>(i) / kSteps;
    const float sway =
        bend * up * up +
        0.07f * tall * up * std::sin(6.0f * clock_ - 3.4f * up + 9.0f * seed);
    const float full = std::lerp(1.0f, top, std::pow(up, 1.3f)) *
                       std::min(0.62f + 1.9f * up, 1.0f);
    ribs[i] = {.at = Vector3Add(flame.at, Vector3Add(Vector3Scale(right_, sway),
                                                     {0.0f, tall * up, 0.0f})),
               .side = Vector3Scale(right_, wide * full),
               .along = noise * up - kRises * clock_,
               .color = Fade(flame.color,
                             flame.left * (1.0f - 0.9f * std::pow(up, 0.9f)))};
  }
  strokes_.Use({.style = Strokes::Style::kFlame,
                .bright = 1.25f,
                .cover = 1.0f,
                .seed = seed,
                .hides = over_outlines_});
  strokes_.Strip(ribs);
}

void Fires::AddRing(const FlameRing& ring) {
  constexpr int kTongues = 22;
  constexpr int kSteps = 6;
  // Of the noise, along a tongue and in a second.
  constexpr float kNoise = 0.8f;
  constexpr float kRises = 1.5f;
  const Vector3 up = Vector3CrossProduct(toward_, right_);
  const float phase = 1.7f * ring.at.x + 2.3f * ring.at.z;
  // In the plane of the ring.
  const auto on = [&](Vector2 at) {
    return Vector3Add(ring.at, Vector3Add(Vector3Scale(right_, at.x),
                                          Vector3Scale(up, at.y)));
  };
  for (int k = 0; k < kTongues; ++k) {
    const float own = phase + 2.4f * static_cast<float>(k);
    const float turn = 2.0f * PI * static_cast<float>(k) / kTongues +
                       0.09f * std::sin(1.3f * clock_ + own);
    const Vector2 out{std::cos(turn), std::sin(turn)};
    const Vector2 foot{ring.foot.x * out.x, ring.foot.y * out.y};
    const float leaps =
        std::sin(3.1f * clock_ + own) * std::sin(1.7f * clock_ + 2.0f * own);
    const float tall = ring.tall * (0.72f + 0.28f * leaps);
    // Its neighbors reach over a part of it.
    const float wide = 1.7f * PI * ring.foot.x / kTongues;
    std::array<Strokes::Rib, kSteps + 1> ribs;
    for (int i = 0; i <= kSteps; ++i) {
      const float share = static_cast<float>(i) / kSteps;
      // Fire goes up, whichever way it starts.
      const float rises = 0.42f * tall * share * share;
      const float sway =
          0.12f * tall * share * std::sin(5.0f * clock_ - 3.0f * share + own);
      const Vector2 at{foot.x + tall * share * out.x - sway * out.y,
                       foot.y + tall * share * out.y + sway * out.x + rises};
      const float full = std::lerp(1.0f, 0.3f, share);
      ribs.at(i) = {
          .at = on(at),
          .side = Vector3Scale(
              Vector3Add(Vector3Scale(right_, -out.y), Vector3Scale(up, out.x)),
              wide * full),
          .along = kNoise * share - kRises * clock_ + own,
          .color = Fade(ring.color, std::min(0.7f + 3.0f * share, 1.0f) *
                                        (1.0f - 0.85f * share))};
    }
    strokes_.Use({.style = Strokes::Style::kFlame,
                  .bright = 1.4f,
                  .cover = 0.6f,
                  .seed = own - std::floor(own),
                  .hides = over_outlines_});
    strokes_.Strip(ribs);
  }
  constexpr int kSparks = 7;
  strokes_.Use({.style = Strokes::Style::kSoft, .bright = 2.2f, .cover = 0.2f});
  for (int k = 0; k < kSparks; ++k) {
    const float own = phase + 1.9f * static_cast<float>(k);
    const float lasts = 1.3f + 0.17f * static_cast<float>(k);
    const float age = clock_ / lasts + own;
    const float share = age - std::floor(age);
    // Another way each time.
    const float turn = 2.4f * std::floor(age) + 2.0f * own;
    const float far = std::lerp(0.75f, 1.75f, share);
    const Vector2 at{
        far * ring.foot.x * std::cos(turn),
        far * ring.foot.y * std::sin(turn) + 0.3f * ring.tall * share * share};
    const float size = 0.075f * ring.tall * std::sin(PI * share);
    strokes_.Sheet(on(at), Vector3Scale(right_, size), Vector3Scale(up, size),
                   {255, 244, 214, 255});
  }
}

void Fires::Draw(const Atmosphere& atmosphere) {
  if (strokes_.triangles() == 0) {
    return;
  }
  // Fires shine through the fog for longer than the land does.
  Atmosphere clear = atmosphere;
  clear.fog_near = std::midpoint(atmosphere.fog_near, atmosphere.fog_far);
  strokes_.Draw(clear, static_cast<float>(rlGetFramebufferHeight()));
}

std::vector<PointLight> FlameLights(const std::vector<Flame>& flames) {
  std::vector<PointLight> lights;
  for (const Flame& flame : flames) {
    const Vector4 color = ColorNormalize(flame.color);
    const float shine = 1.6f * flame.tall;
    lights.push_back(
        {.at = {flame.at.x, flame.at.y + 0.4f * flame.tall, flame.at.z},
         .color = {shine * color.x * color.x, shine * color.y * color.y,
                   shine * color.z * color.z},
         .reach = 5.0f + 7.0f * flame.tall});
  }
  return lights;
}

}  // namespace nanommo
