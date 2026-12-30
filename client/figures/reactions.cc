#include "client/figures/reactions.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

#include <raymath.h>

namespace nanommo {

void Reactions::Hit(uint32_t monster, uint32_t player) {
  blows_[Who({.id = monster, .monster = true})] = Blow{.player = player};
}

void Reactions::HitRival(uint32_t rival, uint32_t player, float weight) {
  Blow& blow = blows_[Who({.id = rival})];
  const Vector2 shoved = blow.shoved;
  blow = Blow{
      .player = player, .weight = weight, .shoved = shoved, .from = shoved};
}

void Reactions::Update(float seconds) {
  for (auto& [who, blow] : blows_) {
    blow.age += seconds;
  }
  std::erase_if(blows_,
                [](const auto& entry) { return entry.second.age > kHeld; });
}

void Reactions::Apply(std::vector<Figure>& figures) {
  std::map<uint32_t, Vector3> players;
  for (const Figure& figure : figures) {
    if (!figure.monster && !figure.npc) {
      players[figure.id] = figure.position;
    }
  }
  for (Figure& figure : figures) {
    const auto found = blows_.find(Who(figure));
    if (found != blows_.end()) {
      Blow& blow = found->second;
      const auto player = players.find(blow.player);
      if (player != players.end()) {
        const Vector3 from = player->second;
        blow.away =
            std::atan2(figure.position.x - from.x, figure.position.z - from.z);
        blow.aimed = true;
      }
      const float t = blow.age;
      const float in = std::min(t / kRockIn, 1.0f);
      const float out = std::max(t - kRockIn, 0.0f);
      figure.flash = std::max(1.0f - t / kFlashTime, 0.0f);
      if (blow.aimed && !figure.riding) {
        figure.lean = kRock * in * std::exp(-out / kRockOut);
      }
      figure.lean_yaw = blow.away;
      if (blow.aimed) {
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
