#include "client/net/slow_time.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace nanommo {

namespace {

// Per second, how fast the speed rises once the slow motion is over.
constexpr float kSpeedsUp = 2.0f;

// Speed over 1 per second behind, which eases the last of the gap out.
constexpr double kSettles = 3.0;

// Seconds. A smaller gap closes at once.
constexpr double kThere = 0.005;

}  // namespace

void SlowTime::Start() {
  slows_ = true;
  since_ = 0.0f;
  speed_ = kSlowest;
}

float SlowTime::Advance(float seconds) {
  if (!slows_) {
    return seconds;
  }
  since_ += seconds;
  if (since_ < kLasts) {
    const float share = since_ / kLasts;
    speed_ = std::lerp(kSlowest, kEases, share * share * (3.0f - 2.0f * share));
  } else {
    speed_ = std::min({speed_ + kSpeedsUp * seconds, kCatchesUp,
                       1.0f + static_cast<float>(kSettles * behind_)});
  }
  const float moved = speed_ * seconds;
  behind_ += seconds - moved;
  if (since_ >= kLasts && behind_ < kThere) {
    slows_ = false;
    behind_ = 0.0;
  }
  return moved;
}

void SlowTime::Follow(const protocol::World& newest, double now) {
  const auto you =
      std::ranges::find(newest.players(), newest.you(), &protocol::Player::id);
  if (you != newest.players().end()) {
    const bool alive = you->motion() != protocol::MOTION_DEAD;
    if (alive && !alive_) {
      *this = SlowTime();
    } else if (!alive && alive_) {
      Start();
    }
    alive_ = alive;
  }
  if (!slows_) {
    worlds_.clear();
    return;
  }
  // The parts of one snapshot arrive apart, with the same time.
  if (worlds_.empty() || worlds_.back().what.sent() != newest.sent()) {
    worlds_.push_back({.at = now, .what = newest});
  } else {
    worlds_.back().what = newest;
  }
  while (worlds_.size() > 1 && worlds_[1].at <= now - behind_) {
    worlds_.pop_front();
  }
}

const protocol::World& SlowTime::Shown(const protocol::World& newest) const {
  return worlds_.empty() ? newest : worlds_.front().what;
}

std::vector<protocol::Event> SlowTime::Due(std::vector<protocol::Event> arrived,
                                           double now) {
  for (protocol::Event& event : arrived) {
    events_.push_back({.at = now, .what = std::move(event)});
  }
  std::vector<protocol::Event> due;
  while (!events_.empty() && events_.front().at <= now - behind_) {
    due.push_back(std::move(events_.front().what));
    events_.pop_front();
  }
  return due;
}

}  // namespace nanommo
