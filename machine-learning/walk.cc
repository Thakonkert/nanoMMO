// Measures a policy's gait and how well it follows commands, on flat and bumpy
// ground.
//   nanommo_rl_walk <policy.json>

#include <algorithm>
#include <array>
#include <exception>
#include <format>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "hne/core/policy_net.hpp"
#include "machine-learning/environment.h"
#include "machine-learning/policy.h"

namespace nanommo {
namespace {

std::vector<float> Act(const hne::PolicyNet& policy, const hne::Tensor& seen) {
  std::vector<float> action(policy.act_size());
  policy.forward(seen.data, action);
  return action;
}

// Duty factor and steps per second of each foot.
void Legs(const Policy& policy) {
  const Creature& creature = *policy.creature;
  const size_t legs = creature.legs.size();
  PerLeg<int> down(legs);
  PerLeg<int> landed(legs);
  const int starts = 30;
  const int steps = 400;
  const int skip = 100;
  int walked = 0;
  for (int start = 0; start < starts; start++) {
    CreatureEnvironment env(creature, start);
    env.Hold({.forward = creature.easy.forward});
    env.HoldGround(0);
    hne::StepResult r{.observation = env.reset(-1)};
    PerLeg<bool> was(legs);
    for (int t = 0; t < steps && !r.terminated && !r.truncated; t++) {
      r = env.step(hne::Action::continuous(Act(policy.net, r.observation)));
      const PerLeg<bool> now = env.body().FeetDown();
      if (t >= skip) {
        walked++;
        for (size_t i = 0; i < legs; i++) {
          down[i] += now[i];
          landed[i] += now[i] && !was[i];
        }
      }
      was = now;
    }
  }
  walked = std::max(walked, 1);
  std::string names;
  std::string share;
  std::string rate;
  for (size_t i = 0; i < legs; i++) {
    names += std::format(" {:>5}", creature.legs[i].name);
    share += std::format(" {:5.2f}", down[i] / static_cast<double>(walked));
    rate += std::format(" {:5.1f}",
                        landed[i] / (walked * CreatureBody::kControlStep));
  }
  std::cout << std::format("walking ahead at {:.1f} m/s, from {} starts\n",
                           creature.easy.forward, starts)
            << "  leg        " << names << "\n"
            << "  foot down  " << share << "\n"
            << "  steps/s    " << rate << "\n";
}

// Commanded and mean measured velocity.
void Commands(const Policy& policy) {
  const Creature& creature = *policy.creature;
  const WalkCommand& easy = creature.easy;
  const double fastest = creature.fastest.forward;
  const std::vector<std::pair<std::string, WalkCommand>> commands = {
      {std::format("forward {}", easy.forward), {.forward = easy.forward}},
      {std::format("forward {}", fastest), {.forward = fastest}},
      {std::format("back {}", creature.easy_back),
       {.forward = -creature.easy_back}},
      {std::format("sideways {}", easy.left), {.left = easy.left}},
      {std::format("turn {}", easy.turn), {.turn = easy.turn}},
      {"arc", creature.arc},
      {"stand", {}},
  };
  std::cout << std::format("{:<6} {:<14} {:>21}  {:>21}\n", "ground", "command",
                           "asked (fwd left turn)", "got");
  for (double bumps : {0.0, 0.04}) {
    CreatureEnvironment env(creature, 7);
    env.HoldGround(bumps);
    for (const auto& [name, command] : commands) {
      env.Hold(command);
      hne::Tensor seen = env.reset(7);
      std::array<double, 3> sum{};
      int counted = 0;
      bool fell = false;
      for (int t = 0; t < 500; t++) {
        const hne::StepResult r =
            env.step(hne::Action::continuous(Act(policy.net, seen)));
        seen = r.observation;
        if (t >= 100) {
          const BodySense s = env.body().Sense();
          sum[0] += s.velocity[0];
          sum[1] += s.velocity[1];
          sum[2] += s.spin[2];
          counted++;
        }
        if (r.terminated || r.truncated) {
          fell = r.terminated;
          break;
        }
      }
      const double n = counted > 0 ? counted : 1;
      std::cout << std::format(
          "{:<6} {:<14} {:6.2f} {:6.2f} {:6.2f}   {:6.2f} {:6.2f} {:6.2f}{}\n",
          bumps > 0 ? "bumpy" : "flat", name, command.forward, command.left,
          command.turn, sum[0] / n, sum[1] / n, sum[2] / n,
          fell ? "  fell" : "");
    }
  }
}

}  // namespace
}  // namespace nanommo

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: nanommo_rl_walk <policy.json>\n";
    return 2;
  }
  try {
    const nanommo::Policy policy = nanommo::LoadPolicy(argv[1]);
    nanommo::Legs(policy);
    std::cout << "\n";
    nanommo::Commands(policy);
  } catch (const std::exception& error) {
    std::cerr << error.what() << "\n";
    return 2;
  }
}
