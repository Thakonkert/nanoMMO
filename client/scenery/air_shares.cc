#include "client/scenery/air_shares.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <span>
#include <vector>

#include "common/terrain/place.h"
#include "common/terrain/tiles.h"

namespace nanommo {

namespace {

// Meters between two frames past which a place is another one.
constexpr float kFar = 60.0f;
// Of a share.
constexpr float kClose = 0.002f;

}  // namespace

void AirShares::Update(std::span<const LandShare> shares, Place at,
                       float seconds) {
  const bool far = std::hypot(at.x - at_.x, at.z - at_.z) > kFar;
  at_ = at;
  std::vector<LandShare> there;
  std::ranges::copy_if(shares, std::back_inserter(there),
                       [](const LandShare& one) { return one.share > 0.0f; });
  const float step = 1.0f - std::exp(-seconds / kLag);
  bool close = true;
  std::vector<LandShare> next = shares_;
  for (const LandShare& one : there) {
    if (std::ranges::find(next, one.land, &LandShare::land) == next.end()) {
      next.push_back({.land = one.land, .share = 0.0f});
    }
  }
  for (LandShare& one : next) {
    const auto to = std::ranges::find(there, one.land, &LandShare::land);
    const float goal = to != there.end() ? to->share : 0.0f;
    one.share += (goal - one.share) * step;
    close = close && std::abs(goal - one.share) < kClose;
  }
  shares_ = shares_.empty() || far || close ? there : next;
}

float AirShares::Of(int land) const {
  const auto found = std::ranges::find(shares_, land, &LandShare::land);
  return found != shares_.end() ? found->share : 0.0f;
}

int AirShares::Most() const {
  const auto most = std::ranges::max_element(shares_, {}, &LandShare::share);
  return most != shares_.end() ? most->land : 0;
}

float WeatherShare(float share) {
  return std::clamp(2.0f * share - 1.0f, 0.0f, 1.0f);
}

}  // namespace nanommo
