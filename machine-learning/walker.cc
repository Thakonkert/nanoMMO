#include "machine-learning/walker.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include <mujoco/mujoco.h>
#include "machine-learning/observation.h"

namespace nanommo {

CreatureWalker::CreatureWalker(Policy policy)
    : body_(*policy.creature),
      net_(std::move(policy.net)),
      last_(body_.creature().joints()) {}

void CreatureWalker::Reset(double x, double y, double yaw) {
  body_.Reset(x, y, 0, yaw);
  std::ranges::fill(last_, 0.0f);
  phase_ = 0;
}

void CreatureWalker::Step(const WalkCommand& command) {
  const std::vector<float> seen =
      Observe(body_, last_, command, body_.data().qpos[2], phase_);
  net_.forward(seen, last_);
  body_.Step(last_);
  phase_ = std::fmod(
      phase_ + body_.creature().gait_hz * CreatureBody::kControlStep, 1.0);
}

void CreatureWalker::Recentre() {
  mjData& d = body_.data();
  d.qpos[0] = 0;
  d.qpos[1] = 0;
  mj_forward(&body_.model(), &d);
}

}  // namespace nanommo
