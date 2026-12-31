#ifndef NANOMMO_CLIENT_SCENERY_BREEZE_H_
#define NANOMMO_CLIENT_SCENERY_BREEZE_H_

#include <raylib.h>

namespace nanommo {

/// The wind as grass, plants and leaves take it, for gusts.glsl. All lands on
/// the screen share one, which runs a gust from a meadow into the trees behind
/// it.
class Breeze {
 public:
  /// In meters, after which the gusts repeat. gusts.glsl has the same.
  static constexpr float kRepeats = 1152.0f;

  /// The wind is in m/s, +x and +z.
  void Update(float seconds, Vector2 wind);

  /// The way it blows, and from 0 to 1, how hard.
  Vector3 wind() const { return {way_.x, way_.y, force_}; }
  /// How far the gusts have run, from 0 to kRepeats along x and z.
  Vector2 drift() const { return drift_; }
  /// In seconds, for what flutters.
  float clock() const { return clock_; }

 private:
  Vector2 way_{0.8f, 0.6f};
  float force_ = 0.0f;
  Vector2 drift_{};
  float clock_ = 0.0f;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_SCENERY_BREEZE_H_
