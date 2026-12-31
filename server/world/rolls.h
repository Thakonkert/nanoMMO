#ifndef NANOMMO_SERVER_WORLD_ROLLS_H_
#define NANOMMO_SERVER_WORLD_ROLLS_H_

#include <random>

#include "common/content/combat.h"
#include "common/protocol/nanommo.pb.h"
#include "server/world/units.h"

namespace nanommo {

/// What a blow does to one target.
struct RolledBlow {
  int damage = 0;
  protocol::HitResult result = protocol::HIT_NORMAL;
};

/// Rolls whether a player's blow is critical. `random` stays as it is at a
/// chance of 0.
RolledBlow RollBlow(const combat::Combat& rules, const Stats& striker,
                    int damage, std::mt19937& random);

}  // namespace nanommo

#endif  // NANOMMO_SERVER_WORLD_ROLLS_H_
