#ifndef NANOMMO_TOOLS_BOT_DASHING_H_
#define NANOMMO_TOOLS_BOT_DASHING_H_

#include <chrono>
#include <optional>
#include <random>

#include "common/terrain/coordinate.h"
#include "common/terrain/ground.h"

namespace nanommo {

/// Whether a dash from here crosses open and dry ground.
bool OpenForADash(const WorldGround& ground, Position at, float yaw);

/// When a bot dashes, which is on long runs and out of the way of a blow.
class Dashing {
 public:
  using Clock = std::chrono::steady_clock;

  struct Run {
    /// Radians.
    float yaw = 0.0f;
    /// Meters to the end of the run.
    float left = 0.0f;
    /// In a battle or after an enemy, where dashes come more often.
    bool fights = false;
  };

  /// Whether to dash now, once per tick. nullopt while the bot stands, walks or
  /// rides.
  bool Update(const WorldGround& ground, Position at,
              const std::optional<Run>& run, Clock::time_point now,
              std::mt19937& random);

  /// Whether to leave the area of a blow by a dash.
  bool Escapes(const WorldGround& ground, Position at, float yaw,
               Clock::time_point now, std::mt19937& random);

 private:
  std::optional<Clock::time_point> set_off_;
  float yaw_ = 0.0f;
  bool fights_ = false;
  /// nullopt before the first run.
  std::optional<Clock::time_point> next_;
  Clock::time_point cooled_;
};

}  // namespace nanommo

#endif  // NANOMMO_TOOLS_BOT_DASHING_H_
