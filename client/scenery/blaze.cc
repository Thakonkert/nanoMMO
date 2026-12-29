#include "client/scenery/blaze.h"

#include <algorithm>
#include <array>
#include <functional>

#include <raymath.h>

namespace nanommo {

namespace {

// Meters, of a player.
constexpr float kTall = 1.8f;

// Where a flame stands on the body, in meters along it from the waist, to the
// side and toward the camera, for a figure as tall as a player.
struct OnFire {
  float along;
  float aside;
  float toward;
  float tall;
  float wide;
};
constexpr std::array<OnFire, 5> kOnFire = {
    {{-0.8f, 0.04f, -0.3f, 1.5f, 0.42f},
     {0.2f, -0.12f, -0.3f, 0.9f, 0.24f},
     {-0.8f, 0.16f, 0.22f, 0.42f, 0.12f},
     {-0.25f, -0.2f, 0.22f, 0.4f, 0.1f},
     {0.3f, 0.16f, 0.22f, 0.34f, 0.09f}}};

}  // namespace

void AddBlaze(const Figure& figure,
              const std::function<float(float x, float z)>& surface,
              Fires& fires) {
  if (!figure.burning || figure.dissolve >= 1.0f) {
    return;
  }
  const float grown = figure.lava || figure.charred > 0.0f
                          ? std::min(4.0f * figure.charred, 1.0f)
                          : 1.0f;
  const float size = figure.height > 0.0f ? figure.height / kTall : 1.0f;
  for (const OnFire& flame : kOnFire) {
    Vector3 foot = Vector3Add(
        OnBody(figure, flame.along),
        Vector3Add(Vector3Scale(fires.right(), size * flame.aside),
                   Vector3Scale(fires.toward(), size * flame.toward)));
    foot.y += figure.lift;
    if (figure.lava) {
      foot.y = std::max(foot.y, surface(foot.x, foot.z)) - 0.06f;
    }
    fires.Add({.at = foot,
               .tall = grown * size * flame.tall,
               .wide = size * flame.wide});
  }
}

}  // namespace nanommo
