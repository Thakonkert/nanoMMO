#ifndef NANOMMO_MACHINE_LEARNING_OBSERVATION_H_
#define NANOMMO_MACHINE_LEARNING_OBSERVATION_H_

#include <span>
#include <vector>

#include "machine-learning/body.h"
#include "machine-learning/creature.h"

namespace nanommo {

/// Gravity, velocity, spin, joint positions and velocities, last action,
/// command, height, sine and cosine of the phase.
constexpr int ObservationSize(const Creature& creature) {
  return 3 + 3 + 3 + 3 * creature.joints() + 3 + 1 + 2;
}

/// Policy input, shared by training and CreatureWalker to keep the two
/// identical. `last` is the last action.
std::vector<float> Observe(const CreatureBody& body,
                           std::span<const float> last,
                           const WalkCommand& command, double height,
                           double phase);

}  // namespace nanommo

#endif  // NANOMMO_MACHINE_LEARNING_OBSERVATION_H_
