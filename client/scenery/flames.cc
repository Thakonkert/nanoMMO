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
