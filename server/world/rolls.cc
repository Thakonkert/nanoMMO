#include "server/world/rolls.h"

#include <random>

namespace nanommo {

RolledBlow RollBlow(const combat::Combat& rules, const Stats& striker,
                    int damage, std::mt19937& random) {
  const float chance = CriticalChance(rules.critical(), striker.critical);
  if (chance <= 0.0f || !std::bernoulli_distribution(chance)(random)) {
    return {.damage = damage};
  }
  return {.damage = CriticalDamage(rules.critical(), damage),
          .result = protocol::HIT_CRITICAL};
}

}  // namespace nanommo
