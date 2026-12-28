#include "machine-learning/gait.h"

#include <cmath>
#include <numbers>

namespace nanommo {

bool Moving(const WalkCommand& command) {
  return std::abs(command.forward) + std::abs(command.left) > 0.05 ||
         std::abs(command.turn) > 0.1;
}

PlannedFoot Planned(const Creature& creature, int leg, double phase,
                    bool moving) {
  double since = phase - creature.legs[leg].lifts;
  if (since < 0) since += 1;
  if (!moving) return {};
  if (since >= creature.swing) {
    return {.ahead = 0.5 - (since - creature.swing) / (1 - creature.swing)};
  }
  const double through = std::numbers::pi * since / creature.swing;
  return {.down = false,
          .height = creature.swing_height * std::sin(through),
          .ahead = -0.5 * std::cos(through)};
}

}  // namespace nanommo
