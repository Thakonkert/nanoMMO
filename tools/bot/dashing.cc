#include "tools/bot/dashing.h"

#include <chrono>
#include <cmath>
#include <numbers>
#include <optional>
#include <random>

#include "common/terrain/terrain.h"

namespace nanommo {

namespace {

// Meters. A dash on the run is 6.2 m long.
constexpr float kFarEnough = 6.5f;
constexpr float kStep = 0.4f;
constexpr int kSteps = static_cast<int>(kFarEnough / kStep);
constexpr float kElbow = 0.5f;

// Of a run in one direction before the dash.
constexpr std::chrono::milliseconds kSettled{500};
constexpr float kStraight = 0.3f;

// Over the 3 s of the cooldown.
constexpr std::chrono::milliseconds kCooldown{3200};
constexpr std::chrono::milliseconds kTryAgain{400};

// Seconds between dashes.
constexpr float kSoonest = 7.0f;
constexpr float kLatest = 20.0f;
constexpr float kSoonestInAFight = 3.5f;
constexpr float kLatestInAFight = 9.0f;

constexpr double kEscapes = 0.6;

std::chrono::milliseconds Pause(bool fights, std::mt19937& random) {
  std::uniform_real_distribution<float> seconds(
      fights ? kSoonestInAFight : kSoonest, fights ? kLatestInAFight : kLatest);
  return std::chrono::milliseconds(static_cast<int>(1000.0f * seconds(random)));
}

float Between(float a, float b) {
  return std::abs(std::remainder(a - b, 2.0f * std::numbers::pi_v<float>));
}

}  // namespace

bool OpenForADash(const WorldGround& ground, Position at, float yaw) {
  const float x = std::sin(yaw);
  const float z = std::cos(yaw);
  for (int step = 1; step <= kSteps; ++step) {
    const float ahead = kStep * static_cast<float>(step);
    for (const float aside : {-kElbow, 0.0f, kElbow}) {
      const Position there{.x = at.x + ahead * x + aside * z,
                           .z = at.z + ahead * z - aside * x,
                           .storey = at.storey};
      const Terrain& terrain = ground.At(there);
      if (!terrain.Walkable(there) || terrain.Swims(there)) {
        return false;
      }
    }
  }
  return true;
}

bool Dashing::Update(const WorldGround& ground, Position at,
                     const std::optional<Run>& run, Clock::time_point now,
                     std::mt19937& random) {
  if (!run) {
    set_off_.reset();
    return false;
  }
  if (!set_off_ || Between(run->yaw, yaw_) > kStraight) {
    set_off_ = now;
  }
  yaw_ = run->yaw;
  if (!next_ || (run->fights && !fights_)) {
    next_ = now + Pause(run->fights, random) / 2;
  }
  fights_ = run->fights;
  if (now < *next_ || now < cooled_ || now - *set_off_ < kSettled ||
      run->left < kFarEnough) {
    return false;
  }
  if (!OpenForADash(ground, at, run->yaw)) {
    next_ = now + kTryAgain;
    return false;
  }
  next_ = now + Pause(run->fights, random);
  cooled_ = now + kCooldown;
  return true;
}

bool Dashing::Escapes(const WorldGround& ground, Position at, float yaw,
                      Clock::time_point now, std::mt19937& random) {
  if (now < cooled_ || !std::bernoulli_distribution(kEscapes)(random) ||
      !OpenForADash(ground, at, yaw)) {
    return false;
  }
  cooled_ = now + kCooldown;
  return true;
}

}  // namespace nanommo
