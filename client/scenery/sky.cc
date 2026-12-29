#include "client/scenery/sky.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

#include <raymath.h>
#include <rlgl.h>

#include "client/render/glsl.h"

namespace nanommo {
namespace {

// In meters, inside the 1000 that raylib draws.
constexpr float kDome = 800.0f;
// In meters above the sea.
constexpr float kLowest = 80.0f;
constexpr float kHighest = 130.0f;
constexpr int kShapes = 8;
constexpr uint32_t kFirstShape = 5;
// Height as a share of the length.
constexpr float kTall = 0.4f;
constexpr int kShadeDisks = 5;
// The picture of the clouds' shade, in pixels and in meters.
constexpr int kShadePixels = 128;
constexpr float kShadeAcross = 400.0f;

class Random {
 public:
  explicit Random(uint32_t seed) : state_(seed) {}

  float Between(float low, float high) {
    state_ += 0x9E3779B9u;
    uint32_t z = state_;
    z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
    z = (z ^ (z >> 13)) * 0xC2B2AE35u;
    z ^= z >> 16;
    return low + (high - low) * static_cast<float>(z >> 8) / 16777216.0f;
  }

 private:
  uint32_t state_;
};

void SetVec3(Shader shader, const char* name, const std::array<float, 3>& v) {
  SetShaderValue(shader, GetShaderLocation(shader, name), v.data(),
                 SHADER_UNIFORM_VEC3);
}

void SetFloat(Shader shader, const char* name, float value) {
  SetShaderValue(shader, GetShaderLocation(shader, name), &value,
                 SHADER_UNIFORM_FLOAT);
}

// How far across the ground the light goes for a meter down.
Vector2 Slant(const Atmosphere& atmosphere) {
  constexpr float kLowest = 0.2f;
  const std::array<float, 3>& sun = atmosphere.sun;
  const Vector3 toward = Vector3Normalize({sun[0], sun[1], sun[2]});
  return Vector2Scale({toward.x, toward.z}, 1.0f / std::max(toward.y, kLowest));
}

// The share of the clouds that are out on their own, and not in the ceiling.
float Out(const Atmosphere& atmosphere) {
  return atmosphere.cloudiness * (1.0f - atmosphere.overcast);
}

}  // namespace

Sky::Sky()
    : dome_shader_(LoadGlslFiles("sky.vert", "sky.frag")),
      cloud_shader_(LoadGlslFiles("clouds.vert", "clouds.frag")),
      shade_shader_(LoadGlslFiles("whole.vert", "shade.frag")),
      shade_(kShadePixels, kShadeAcross, 1,
             RL_PIXELFORMAT_UNCOMPRESSED_R8G8B8A8),
      dome_(LoadModelFromMesh(GenMeshSphere(1.0f, 24, 32))) {
  dome_.materials[0].shader = dome_shader_;
  for (int i = 0; i < kShapes; ++i) {
    const std::vector<CloudLobe> lobes =
        CumulusLobes(kFirstShape + 31u * static_cast<uint32_t>(i), kTall);
    Shape shape{.model = LoadModelFromMesh(CumulusMesh(lobes)),
                .shade = CumulusShade(lobes, kShadeDisks)};
    shape.model.materials[0].shader = cloud_shader_;
    shapes_.push_back(std::move(shape));
  }
}

Sky::~Sky() {
  UnloadModel(dome_);
  for (const Shape& shape : shapes_) {
    UnloadModel(shape.model);
  }
  UnloadShader(dome_shader_);
  UnloadShader(cloud_shader_);
  UnloadShader(shade_shader_);
}

void Sky::Reshade() {
  UnloadShader(dome_shader_);
  UnloadShader(cloud_shader_);
  UnloadShader(shade_shader_);
  shade_shader_ = LoadGlslFiles("whole.vert", "shade.frag");
  dome_shader_ = LoadGlslFiles("sky.vert", "sky.frag");
  cloud_shader_ = LoadGlslFiles("clouds.vert", "clouds.frag");
  dome_.materials[0].shader = dome_shader_;
  for (Shape& shape : shapes_) {
    shape.model.materials[0].shader = cloud_shader_;
  }
}

void Sky::Gather(uint32_t seed, std::vector<SkyIsland> islands) {
  // In meters over the top of an island, for its trees.
  constexpr float kRoom = 22.0f;
  islands_ = std::move(islands);
  float lowest = kLowest;
  shaded_ = 0.0f;
  for (const SkyIsland& island : islands_) {
    lowest = std::max(lowest, island.height + kRoom);
    const float under = island.height - island.deep;
    shaded_ = shaded_ > 0.0f ? std::min(shaded_, under) : under;
  }
  Random random(seed * 7919u + 17u);
  clouds_.clear();
  for (int i = 0; i < kClouds; ++i) {
    Cloud cloud;
    cloud.at = {random.Between(-kSpread / 2, kSpread / 2),
                random.Between(-kSpread / 2, kSpread / 2)};
    cloud.height =
        random.Between(lowest, std::max(kHighest, lowest + kHighest - kLowest));
    cloud.rank = random.Between(0.0f, 1.0f);
    cloud.length = random.Between(55.0f, 120.0f);
    cloud.turn = random.Between(0.0f, 2.0f * PI);
    cloud.shape = static_cast<std::size_t>(random.Between(0.0f, 1.0f) *
                                           static_cast<float>(shapes_.size()));
    clouds_.push_back(cloud);
  }
}

Vector2 Sky::Blown(const Cloud& cloud, const Camera3D& camera,
                   float seconds) const {
  const Vector2 at = Vector2Add(cloud.at, Vector2Scale(kWind, seconds));
  const auto wrap = [](float d) {
    return d - kSpread * std::floor((d + kSpread / 2) / kSpread);
  };
  return {camera.position.x + wrap(at.x - camera.position.x),
          camera.position.z + wrap(at.y - camera.position.z)};
}

void Sky::Draw(const Camera3D& camera, const Atmosphere& atmosphere,
               float seconds) const {
  SetVec3(dome_shader_, "horizon", atmosphere.sky);
  SetVec3(dome_shader_, "zenith", atmosphere.zenith);
  SetVec3(dome_shader_, "sun", atmosphere.sun);
  SetVec3(dome_shader_, "disc", atmosphere.disc);
  SetVec3(dome_shader_, "disc_low", atmosphere.disc_low);
  SetFloat(dome_shader_, "size", atmosphere.disc_size);
  SetFloat(dome_shader_, "swell", atmosphere.swell);
  SetFloat(dome_shader_, "sky_glow", atmosphere.sky_glow);
  SetFloat(dome_shader_, "rays", static_cast<float>(atmosphere.rays));
  SetFloat(dome_shader_, "ray_glow", atmosphere.ray_glow);
  SetFloat(dome_shader_, "moon", atmosphere.moon);
  SetFloat(dome_shader_, "phase", atmosphere.moon_phase);
  SetFloat(dome_shader_, "patches", atmosphere.patches);
  SetFloat(dome_shader_, "stars", atmosphere.stars);
  SetFloat(dome_shader_, "seconds", seconds);
  SetFloat(dome_shader_, "overcast", atmosphere.overcast);
  SetFloat(dome_shader_, "veil", atmosphere.veil);
  SetVec3(dome_shader_, "clouds", atmosphere.clouds);
  SetVec3(dome_shader_, "under", atmosphere.under);
  SetVec3(dome_shader_, "auroraLow", atmosphere.aurora_low);
  SetVec3(dome_shader_, "auroraHigh", atmosphere.aurora_high);
  SetFloat(dome_shader_, "aurora", atmosphere.aurora);
  SetFloat(dome_shader_, "rainbow", atmosphere.rainbow);
  SetFloat(dome_shader_, "flash", atmosphere.flash);
  SetVec3(dome_shader_, "strike", atmosphere.strike);
  rlDisableBackfaceCulling();
  rlDisableDepthMask();
  DrawModelEx(dome_, camera.position, {0.0f, 1.0f, 0.0f}, 0.0f,
              {kDome, kDome, kDome}, WHITE);
  rlEnableDepthMask();
  rlEnableBackfaceCulling();

  SetVec3(cloud_shader_, "eye",
          {camera.position.x, camera.position.y, camera.position.z});
  SetVec3(cloud_shader_, "sun", atmosphere.sun);
  SetVec3(cloud_shader_, "clouds", atmosphere.clouds);
  SetVec3(cloud_shader_, "under", atmosphere.under);
  SetVec3(cloud_shader_, "horizon", atmosphere.sky);
  // Gone before the square's edge, where they jump to the other side.
  SetFloat(cloud_shader_, "fadeNear", 0.28f * kSpread);
  SetFloat(cloud_shader_, "fadeFar", 0.48f * kSpread);
  for (const Cloud& cloud : clouds_) {
    if (cloud.rank >= Out(atmosphere)) {
      continue;
    }
    const Vector2 at = Blown(cloud, camera, seconds);
    DrawModelEx(shapes_[cloud.shape].model, {at.x, cloud.height, at.y},
                {0.0f, 1.0f, 0.0f}, RAD2DEG * cloud.turn,
                {cloud.length, cloud.length, cloud.length}, WHITE);
  }
}

std::array<Vector4, Sky::kShadows> Sky::Shadows(const Camera3D& camera,
                                                const Atmosphere& atmosphere,
                                                float seconds) const {
  std::vector<Vector4> disks;
  for (const Cloud& cloud : clouds_) {
    if (cloud.rank >= Out(atmosphere)) {
      continue;
    }
    const Vector2 at = Blown(cloud, camera, seconds);
    for (const CloudLobe& disk : shapes_[cloud.shape].shade) {
      const Vector3 off = Vector3Scale(
          Vector3RotateByAxisAngle(disk.at, {0.0f, 1.0f, 0.0f}, cloud.turn),
          cloud.length);
      disks.push_back({at.x + off.x, at.y + off.z, cloud.height + off.y,
                       cloud.length * disk.radius});
    }
  }
  const auto away = [&](const Vector4& disk) {
    return Vector2Distance({disk.x, disk.y},
                           {camera.target.x, camera.target.z});
  };
  std::ranges::sort(disks, {}, away);
  std::array<Vector4, kShadows> shadows{};
  std::copy_n(disks.begin(), std::min<size_t>(disks.size(), kShadows),
              shadows.begin());
  return shadows;
}

bool Sky::Shades(const Atmosphere& atmosphere) const {
  return shade_.ready() && (!islands_.empty() ||
                            std::ranges::any_of(clouds_, [&](const Cloud& c) {
                              return c.rank < Out(atmosphere);
                            }));
}

void Sky::CastShade(const Camera3D& camera, const Atmosphere& atmosphere,
                    float seconds) const {
  if (!Shades(atmosphere)) {
    return;
  }
  const Vector2 slant = Slant(atmosphere);
  const Vector3& at = camera.target;
  // From above, the land is in view much further away.
  constexpr float kWidest = 900.0f;
  shade_.set_across(
      std::clamp(2.0f * atmosphere.fog_far, kShadeAcross, kWidest));
  shade_.Begin({at.x - slant.x * at.y, at.z - slant.y * at.y});
  const std::array<Vector4, kShadows> shadows =
      Shadows(camera, atmosphere, seconds);
  SetShaderValueV(shade_shader_, GetShaderLocation(shade_shader_, "clouds"),
                  shadows.data(), SHADER_UNIFORM_VEC4, kShadows);
  const Vector3 place = shade_.place();
  SetShaderValue(shade_shader_, GetShaderLocation(shade_shader_, "place"),
                 &place, SHADER_UNIFORM_VEC3);
  SetShaderValue(shade_shader_, GetShaderLocation(shade_shader_, "slant"),
                 &slant, SHADER_UNIFORM_VEC2);
  SetFloat(shade_shader_, "shade", kShade);
  // About where an island is as wide as it gets.
  constexpr float kWaist = 0.15f;
  constexpr float kIslandShade = 0.72f;
  std::array<Vector4, kIslands> places{};
  std::array<Vector4, kIslands> ways{};
  // The closest, if several lands have more.
  std::vector<SkyIsland> closest = islands_;
  if (closest.size() > kIslands) {
    std::ranges::partial_sort(closest, closest.begin() + kIslands, {},
                              [&at](const SkyIsland& island) {
                                return std::hypot(island.x - at.x,
                                                  island.z - at.z);
                              });
  }
  const int count = static_cast<int>(std::min(closest.size(), kIslands));
  for (int k = 0; k < count; ++k) {
    const SkyIsland& island = closest[k];
    const float turn = 2.0f * PI * island.facing;
    places[k] = {island.x, island.z, island.height - kWaist * island.deep,
                 0.5f * island.across};
    ways[k] = {std::sin(turn), -std::cos(turn), island.wide,
               static_cast<float>(island.seed)};
  }
  SetShaderValue(shade_shader_, GetShaderLocation(shade_shader_, "islandCount"),
                 &count, SHADER_UNIFORM_INT);
  SetShaderValueV(shade_shader_, GetShaderLocation(shade_shader_, "islands"),
                  places.data(), SHADER_UNIFORM_VEC4, kIslands);
  SetShaderValueV(shade_shader_, GetShaderLocation(shade_shader_, "islandWays"),
                  ways.data(), SHADER_UNIFORM_VEC4, kIslands);
  SetFloat(shade_shader_, "islandShade", kIslandShade);
  shade_.Fill(shade_shader_);
  shade_.End();
  shade_.Bind(0, kShadeSlot);
}

void Sky::Shade(Shader shader, const Atmosphere& atmosphere) const {
  const Vector3 place = shade_.place();
  SetShaderValue(shader, GetShaderLocation(shader, "cloudPlace"), &place,
                 SHADER_UNIFORM_VEC3);
  const Vector2 slant = Slant(atmosphere);
  SetShaderValue(shader, GetShaderLocation(shader, "slant"), &slant,
                 SHADER_UNIFORM_VEC2);
  SetShaderValue(shader, GetShaderLocation(shader, "cloudMap"), &kShadeSlot,
                 SHADER_UNIFORM_INT);
  SetFloat(shader, "cloudShade", Shades(atmosphere) ? kShade : 0.0f);
  SetFloat(shader, "islandsFrom", shaded_);
}

}  // namespace nanommo
