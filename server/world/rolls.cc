#include "server/world/rolls.h"

#include <optional>
#include <random>

namespace nanommo {

RolledBlow RollBlow(const combat::Combat& rules, const Stats& striker,
                    std::optional<int> dodge, int damage,
                    std::mt19937& random) {
  const float misses =
      dodge ? MissChance(rules.miss(), striker.accuracy, *dodge) : 0.0f;
  const float critical = CriticalChance(rules.critical(), striker.critical);
  if (misses + critical <= 0.0f) {
    return {.damage = damage};
  }
  const float roll = std::uniform_real_distribution<float>()(random);
  if (roll < misses) {
    return {.result = protocol::HIT_MISSED};
  }
  if (roll < misses + critical) {
    return {.damage = CriticalDamage(rules.critical(), damage),
            .result = protocol::HIT_CRITICAL};
  }
  return {.damage = damage};
}

bool RollMiss(const combat::Miss& rules, int accuracy, int dodge,
              std::mt19937& random) {
  const float chance = MissChance(rules, accuracy, dodge);
  return chance > 0.0f && std::bernoulli_distribution(chance)(random);
}

}  // namespace nanommo
