#include "client/figures/reactions.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>
#include <vector>

#include <raymath.h>

namespace nanommo {

void Reactions::Hit(uint32_t monster, uint32_t player) {
  blows_[Who({.id = monster, .monster = true})] =
      Blow{.by = Who({.id = player})};
}

Reactions::Blow& Reactions::Strike(uint32_t player) {
  const auto [entry, fresh] = blows_.try_emplace(Who({.id = player}));
  Blow& blow = entry->second;
  const Vector2 shoved = blow.shoved;
  blow = Blow{
      .first = fresh || blow.age > kFlurry, .shoved = shoved, .from = shoved};
  return blow;
}

void Reactions::HitRival(uint32_t rival, uint32_t player, float weight) {
  Blow& blow = Strike(rival);
  blow.by = Who({.id = player});
  blow.weight = weight;
}

void Reactions::Hurt(uint32_t player, uint32_t amount) {
  const auto last = blows_.find(Who({.id = player}));
  if (last != blows_.end() && last->second.by != 0 &&
      last->second.age < kKnown) {
    return;
  }
  Strike(player).amount = amount;
}

void Reactions::Update(float seconds) {
  for (auto& [who, blow] : blows_) {
    blow.age += seconds;
  }
  std::erase_if(blows_,
                [](const auto& entry) { return entry.second.age > kHeld; });
}

void Reactions::FindAttacker(const Figure& struck,
                             const std::vector<Figure>& figures, Blow& blow) {
  const float share = static_cast<float>(std::exchange(blow.amount, 0)) /
                      static_cast<float>(std::max(struck.max_health, 1));
  blow.weight = std::clamp(0.7f + 3.0f * share, 0.7f, 1.8f);
  float nearest = kStrikesFrom;
  for (const Figure& other : figures) {
    const bool strikes = other.to == protocol::MOTION_ATTACK ||
                         other.to == protocol::MOTION_SKILL;
    const float away = Vector3Distance(other.position, struck.position);
    if (other.monster && (strikes || other.prey == struck.id) &&
        away < nearest) {
      nearest = away;
      blow.by = Who(other);
    }
  }
}

void Reactions::ApplyTo(Figure& figure, Blow& blow) const {
  const float t = blow.age;
  const float in = std::min(t / kRockIn, 1.0f);
  const float out = std::max(t - kRockIn, 0.0f);
  figure.lean_yaw = blow.away;
  if (blow.aimed && !figure.riding) {
    figure.lean = kRock * in *
                  std::exp(-out / (figure.monster ? kRockOut : kPlayerRockOut));
  }
  if (figure.monster) {
    figure.flash = std::max(1.0f - t / kFlashTime, 0.0f);
    return;
  }
  // Under kPales of world.frag.
  constexpr float kRed = 0.65f;
  figure.struck = std::max(1.0f - t / kStruckTime, 0.0f);
  if (!blow.aimed || !blow.first) {
    figure.struck = std::min(figure.struck, kRed);
  }
  if (!blow.aimed) {
    return;
  }
  const float back =
      std::clamp((t - kFlinchHeld) / (kFlinchOut - kFlinchHeld), 0.0f, 1.0f);
  figure.flinch = std::min(t / kFlinchIn, 1.0f) *
                  (1.0f - back * back * (3.0f - 2.0f * back)) *
                  std::clamp(0.6f + 0.4f * blow.weight, 0.8f, 1.3f);
}

void Reactions::Apply(std::vector<Figure>& figures) {
  std::map<uint64_t, Vector3> places;
  for (const Figure& figure : figures) {
    if (!figure.npc) {
      places[Who(figure)] = figure.position;
    }
  }
  for (Figure& figure : figures) {
    const auto found = figure.npc ? blows_.end() : blows_.find(Who(figure));
    if (found != blows_.end()) {
      Blow& blow = found->second;
      if (blow.amount > 0) {
        FindAttacker(figure, figures, blow);
      }
      if (const auto by = places.find(blow.by); by != places.end()) {
        const Vector3 from = by->second;
        const Vector3 at = places.at(Who(figure));
        blow.away = std::atan2(at.x - from.x, at.z - from.z);
        blow.aimed = true;
      }
      ApplyTo(figure, blow);
      if (blow.aimed) {
        const float in = std::min(blow.age / kRockIn, 1.0f);
        const float out = std::max(blow.age - kRockIn, 0.0f);
        const Vector2 way{std::sin(blow.away), std::cos(blow.away)};
        const float far = kShove * blow.weight * std::exp(-out / kShoveOut);
        blow.shoved = Vector2Lerp(blow.from, Vector2Scale(way, far), in);
      }
      // The camera follows you.
      if (!figure.you) {
        figure.position.x += blow.shoved.x;
        figure.position.z += blow.shoved.y;
      }
    }
    if (figure.monster && figure.lift > 0.0f) {
      figure.lean += kTumble * figure.lift;
      if (found != blows_.end()) {
        figure.lean_yaw = found->second.away;
      }
    }
  }
}

}  // namespace nanommo
