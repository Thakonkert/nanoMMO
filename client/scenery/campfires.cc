#include "client/scenery/campfires.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <raymath.h>
#include <rlgl.h>

#include "common/terrain/noise.h"

namespace nanommo {

namespace {

constexpr int kStones = 6;
constexpr float kRing = 0.6f;
constexpr Color kAshes = {48, 42, 38, 255};
constexpr Color kLog = {104, 68, 40, 255};

constexpr float kDamp = 0.08f;
constexpr float kSoaked = 0.3f;

constexpr int kPuffs = 10;
constexpr Color kSmoke = {80, 76, 72, 255};
constexpr Color kSteam = {215, 218, 224, 255};

void Blob(Vector3 at, float wide, float tall, Vector3 right, Color color) {
  constexpr int kSides = 8;
  const auto rim = [&](int k) {
    const float turn = 2.0f * PI * static_cast<float>(k) / kSides;
    rlColor4ub(color.r, color.g, color.b, 0);
    rlVertex3f(at.x + right.x * wide * std::cos(turn),
               at.y + tall * std::sin(turn),
               at.z + right.z * wide * std::cos(turn));
  };
  for (int i = 0; i < kSides; ++i) {
    rlColor4ub(color.r, color.g, color.b, color.a);
    rlVertex3f(at.x, at.y, at.z);
    rim(i);
    rim(i + 1);
  }
}

float Seen(Vector3 at, const Camera3D& camera, const Atmosphere& atmosphere) {
  const float away = Vector3Distance(at, camera.position);
  return 1.0f - std::clamp((away - atmosphere.fog_near) /
                               (atmosphere.fog_far - atmosphere.fog_near),
                           0.0f, 1.0f);
}

Color InAir(Color smoke, const Atmosphere& atmosphere) {
  const auto shade = [&](unsigned char value, int c) {
    const float lit =
        0.5f * atmosphere.sky[c] +
        0.45f * (atmosphere.ambient[c] + 0.6f * atmosphere.sunlight[c]);
    return static_cast<unsigned char>(value * std::min(1.0f, lit));
  };
  return {shade(smoke.r, 0), shade(smoke.g, 1), shade(smoke.b, 2), 255};
}

}  // namespace

std::vector<Vector3> CampfireSpots(const Terrain& terrain,
                                   const world::Town& town) {
  std::vector<Vector3> spots;
  for (const world::Place& place : town.campfires()) {
    if (terrain.Walkable(place.x(), place.z())) {
      spots.push_back(
          {place.x(), terrain.Height(place.x(), place.z()), place.z()});
    }
  }
  return spots;
}

std::vector<Rock> CampfireStones(const std::vector<Vector3>& spots) {
  std::vector<Rock> stones;
  for (std::size_t fire = 0; fire < spots.size(); ++fire) {
    const Vector3& at = spots[fire];
    const auto roll = [fire](int stone, int die) {
      return static_cast<float>(
                 Hash(static_cast<uint32_t>(fire) * 31u + 900u, stone, die) &
                 0xffff) /
             65535.0f;
    };
    const int count = kStones + static_cast<int>(roll(-1, 0) * 2.99f);
    for (int i = 0; i < count; ++i) {
      if (i > 0 && roll(i, 0) < 0.15f) {
        continue;
      }
      const float turn = 2.0f * PI *
                         (static_cast<float>(i) + 0.6f * (roll(i, 1) - 0.5f)) /
                         static_cast<float>(count);
      const float out = kRing * (0.9f + 0.25f * roll(i, 2));
      stones.push_back(
          {.x = at.x + out * std::cos(turn),
           .z = at.z + out * std::sin(turn),
           .size = 0.24f + 0.14f * roll(i, 3),
           .yaw = -turn - PI / 2.0f + 0.7f * (roll(i, 4) - 0.5f),
           .seed = Hash(static_cast<uint32_t>(fire) + 950u, i, 0)});
    }
  }
  return stones;
}

std::vector<Cube> CampfireCubes(const std::vector<Vector3>& spots) {
  std::vector<Cube> cubes;
  for (const Vector3& at : spots) {
    cubes.push_back({.position = {at.x, at.y + 0.02f, at.z},
                     .size = {0.9f, 0.05f, 0.9f},
                     .color = kAshes,
                     .shape = Shape::kDisc});
    cubes.push_back({.position = {at.x, at.y + 0.1f, at.z},
                     .size = {0.85f, 0.13f, 0.15f},
                     .color = kLog});
    cubes.push_back({.position = {at.x, at.y + 0.2f, at.z},
                     .size = {0.15f, 0.13f, 0.85f},
                     .color = kLog});
  }
  return cubes;
}

float Burning(float wetness) {
  return 1.0f - std::clamp((wetness - kDamp) / (kSoaked - kDamp), 0.0f, 1.0f);
}

float Crackle(const std::vector<Vector3>& spots, Vector3 at, float wetness) {
  float nearest = 1e9f;
  for (const Vector3& spot : spots) {
    nearest = std::min(nearest, Vector3Distance(spot, at));
  }
  return Burning(wetness) *
         std::clamp(1.0f - (nearest - 2.0f) / 10.0f, 0.0f, 1.0f);
}

std::vector<Flame> CampfireFlames(const std::vector<Vector3>& spots,
                                  float wetness, float clock) {
  std::vector<Flame> flames;
  const float burning = Burning(wetness);
  if (burning <= 0.0f) {
    return flames;
  }
  for (const Vector3& at : spots) {
    // The rain makes it sputter.
    const float sputter =
        burning * (1.0f - (1.0f - burning) *
                              (0.5f + 0.5f * std::sin(17.0f * clock + at.x) *
                                          std::sin(5.3f * clock)));
    flames.push_back({.at = {at.x, at.y + 0.1f, at.z},
                      .tall = 0.95f * sputter,
                      .wide = 0.34f * (0.5f + 0.5f * sputter)});
  }
  return flames;
}

void DrawCampfireSmoke(const std::vector<Vector3>& spots,
                       const Camera3D& camera, const Atmosphere& atmosphere,
                       const protocol::Sky& sky, float wetness, float clock) {
  if (spots.empty()) {
    return;
  }
  const Vector3 ahead = Vector3Subtract(camera.target, camera.position);
  const Vector3 right = Vector3Normalize({-ahead.z, 0.0f, ahead.x});
  const Vector2 wind = {sky.wind_x(), sky.wind_z()};
  const float burning = Burning(wetness);
  const Color steam = ColorLerp(kSmoke, kSteam, std::min(1.0f, 2.0f * wetness));
  const Color smoke = InAir(steam, atmosphere);
  rlDisableBackfaceCulling();
  rlDisableDepthMask();
  rlBegin(RL_TRIANGLES);
  for (std::size_t k = 0; k < spots.size(); ++k) {
    const Vector3& fire = spots[k];
    const float phase = 0.37f * static_cast<float>(k);
    const float thick =
        (0.15f + 0.85f * (1.0f - burning)) * Seen(fire, camera, atmosphere);
    for (int i = 0; i < kPuffs; ++i) {
      const float age = std::fmod(
          clock * 0.22f + phase + static_cast<float>(i) / kPuffs, 1.0f);
      const float up = 3.5f * age;
      const Vector3 at = {
          fire.x + 0.06f * wind.x * up + 0.2f * std::sin(clock * 0.7f + i),
          fire.y + 0.35f + up, fire.z + 0.06f * wind.y * up};
      const float size = 0.2f + 0.7f * age;
      Blob(at, size, size, right,
           Fade(smoke,
                0.45f * thick * (1.0f - age) * std::min(1.0f, 6.0f * age)));
    }
  }
  rlEnd();
  // While the depth mask is off, which keeps the smoke out of the outlines.
  rlDrawRenderBatchActive();
  rlEnableDepthMask();
  rlEnableBackfaceCulling();
}

void DrawChimneys(const std::vector<Chimney>& chimneys, const Camera3D& camera,
                  const Atmosphere& atmosphere, const protocol::Sky& sky,
                  float clock) {
  constexpr int kWisps = 9;
  constexpr float kFar = 90.0f;
  const Vector3 ahead = Vector3Subtract(camera.target, camera.position);
  const Vector3 right = Vector3Normalize({-ahead.z, 0.0f, ahead.x});
  const Vector3 looking = Vector3Normalize(ahead);
  rlDisableBackfaceCulling();
  rlDisableDepthMask();
  rlBegin(RL_TRIANGLES);
  for (std::size_t k = 0; k < chimneys.size(); ++k) {
    const Chimney& chimney = chimneys[k];
    const Vector3 to = Vector3Subtract(chimney.at, camera.position);
    if (Vector3Length(to) > kFar || Vector3DotProduct(to, looking) < -6.0f) {
      continue;
    }
    const Color smoke = InAir(chimney.smoke, atmosphere);
    const float seen = Seen(chimney.at, camera, atmosphere);
    const float phase = 0.31f * static_cast<float>(k);
    for (int i = 0; i < kWisps; ++i) {
      const float age = std::fmod(
          0.11f * clock + phase + static_cast<float>(i) / kWisps, 1.0f);
      const float up = 5.2f * age;
      // The wind takes hold of it over the roofs.
      const float blown = 0.55f * up * age;
      const float curl =
          0.35f * age * std::sin(0.8f * clock + 2.1f * static_cast<float>(i));
      const Vector3 at = {chimney.at.x + sky.wind_x() * blown + right.x * curl,
                          chimney.at.y + up,
                          chimney.at.z + sky.wind_z() * blown + right.z * curl};
      const float size = 0.14f + 1.05f * age;
      Blob(at, size, 0.85f * size, right,
           Fade(smoke, 0.5f * seen * (1.0f - age) * (1.0f - age) *
                           std::min(1.0f, 8.0f * age)));
    }
  }
  rlEnd();
  rlDrawRenderBatchActive();
  rlEnableDepthMask();
  rlEnableBackfaceCulling();
}

}  // namespace nanommo
