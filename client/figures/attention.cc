#include "client/figures/attention.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace nanommo {

namespace {

bool Stands(const Figure& figure) {
  return figure.to == protocol::MOTION_IDLE && figure.emote == 0 &&
         figure.stance == 0 && figure.harvesting == 0 && !figure.petted;
}

bool Looks(const Figure& figure) {
  if (figure.monster || figure.animal) {
    return false;
  }
  return Stands(figure) || (figure.npc && figure.to == protocol::MOTION_WALK);
}

// Radians to the left of where it faces, from -pi to pi.
float SideOf(const Figure& figure, const Figure& other) {
  return std::remainder(std::atan2(other.position.x - figure.position.x,
                                   other.position.z - figure.position.z) -
                            figure.yaw,
                        2.0f * std::numbers::pi_v<float>);
}

// A look of some seconds, and then short ones with pauses between them, since
// being stared at is uncanny. `near` is in seconds.
bool Watches(uint64_t who, float near) {
  constexpr float kFirst = 5.0f;
  constexpr float kPause = 6.0f;
  constexpr float kAgain = 2.5f;
  // Seconds until someone looks up, by who it is.
  const float slow = 0.15f + 0.1f * static_cast<float>(who % 7);
  const float into = near - slow;
  return into > 0.0f &&
         (into < kFirst || std::fmod(into - kFirst, kPause + kAgain) > kPause);
}

bool Targets(const Figure& figure, const Figure& other) {
  return !figure.npc && !other.npc && other.id != 0 &&
         other.id == (other.monster ? figure.target : figure.target_player);
}

// The target, or the closest one in sight. Someone else has to be closer by a
// step than the one looked at `before`.
const Figure* Choose(const Figure& figure, uint64_t before,
                     const std::vector<Figure>& figures) {
  constexpr float kStep = Attention::kLoses - Attention::kNotices;
  const Figure* chosen = nullptr;
  float closest = Attention::kNotices;
  for (const Figure& other : figures) {
    if (&other == &figure || other.to == protocol::MOTION_DEAD ||
        other.storey != figure.storey) {
      continue;
    }
    const bool target = Targets(figure, other);
    if (!target && (other.monster || (figure.npc && other.npc))) {
      continue;
    }
    float away = std::hypot(other.position.x - figure.position.x,
                            other.position.z - figure.position.z);
    if (Who(other) == before) {
      away -= kStep;
    }
    if ((!target && away >= closest) ||
        std::abs(SideOf(figure, other)) > Attention::kSees) {
      continue;
    }
    if (target) {
      return &other;
    }
    closest = away;
    chosen = &other;
  }
  return chosen;
}

}  // namespace

void Attention::Update(std::vector<Figure>& figures, float seconds) {
  // The share of a turn left after a second is e to the minus this.
  constexpr float kFollows = 7.0f;
  // Radians a second.
  constexpr float kFastest = 3.5f;
  for (auto& [who, look] : looks_) {
    look.seen = false;
  }
  for (Figure& figure : figures) {
    if (figure.monster || figure.animal) {
      continue;
    }
    const uint64_t who = Who(figure);
    Look& look = looks_[who];
    look.seen = true;
    const Figure* at =
        Looks(figure) ? Choose(figure, look.at, figures) : nullptr;
    const uint64_t next = at != nullptr ? Who(*at) : 0;
    look.near = next == look.at ? look.near + seconds : 0.0f;
    look.at = next;
    float to = 0.0f;
    if (at != nullptr && (at->monster || Watches(who, look.near))) {
      to = std::clamp(SideOf(figure, *at), -kTurns, kTurns);
    }
    const float most = kFastest * seconds;
    look.turned +=
        std::clamp((to - look.turned) * (1.0f - std::exp(-kFollows * seconds)),
                   -most, most);
    figure.glance = std::clamp(figure.glance + look.turned, -kTurns, kTurns);
  }
  std::erase_if(looks_, [](const auto& look) { return !look.second.seen; });
}

}  // namespace nanommo
