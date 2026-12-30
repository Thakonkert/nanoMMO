#ifndef NANOMMO_CLIENT_FIGURES_REACTIONS_H_
#define NANOMMO_CLIENT_FIGURES_REACTIONS_H_

#include <cstdint>
#include <map>
#include <vector>

#include <raylib.h>

#include "client/figures/animator.h"

namespace nanommo {

/// How monsters and rivals take blows, with a flash, a rock back, a tumble for
/// monsters and a shove for rivals, whom the server leaves where they are.
class Reactions {
 public:
  /// In seconds.
  static constexpr float kFlashTime = 0.15f;
  /// In radians at most, and in seconds to get there and back.
  static constexpr float kRock = 0.3f;
  static constexpr float kRockIn = 0.03f;
  static constexpr float kRockOut = 0.12f;
  /// In radians for each meter up.
  static constexpr float kTumble = 0.6f;
  /// In meters for a weight of 1, and in seconds to get back.
  static constexpr float kShove = 0.2f;
  static constexpr float kShoveOut = 0.16f;
  /// In seconds, long enough for a monster thrown up to come down.
  static constexpr float kHeld = 2.0f;

  void Hit(uint32_t monster, uint32_t player);

  /// `weight` is that of the Beat.
  void HitRival(uint32_t rival, uint32_t player, float weight);

  void Update(float seconds);

  void Apply(std::vector<Figure>& figures);

 private:
  struct Blow {
    uint32_t player = 0;
    float age = 0.0f;
    float away = 0.0f;
    bool aimed = false;
    float weight = 0.0f;
    /// In meters east and south, now and when the blow landed.
    Vector2 shoved{0.0f, 0.0f};
    Vector2 from{0.0f, 0.0f};
  };

  /// By Who().
  std::map<uint64_t, Blow> blows_;
};

}  // namespace nanommo

#endif  // NANOMMO_CLIENT_FIGURES_REACTIONS_H_
