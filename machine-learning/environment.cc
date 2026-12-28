#include "machine-learning/environment.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <utility>
#include <vector>

#include "machine-learning/gait.h"
#include "machine-learning/observation.h"

namespace nanommo {
namespace {

constexpr double kPi = std::numbers::pi;
/// 20 s at 50 Hz.
constexpr int kEpisodeSteps = 1000;
constexpr int kCommandSteps = 200;
/// Fraction of episodes on bumpy ground, and the greatest height of the bumps
/// in meters.
constexpr double kRough = 0.5;
constexpr double kBumps = 0.04;
constexpr double kGaitWeight = 2;

}  // namespace

CreatureEnvironment::CreatureEnvironment(const Creature& creature,
                                         uint32_t seed)
    : creature_(creature),
      body_(creature),
      random_(seed),
      ground_(kGroundSamples * kGroundSamples, 0.0),
      last_(creature.joints()) {
  body_.Reset(0, 0, 0, 0);
  for (const auto& foot : body_.Feet()) places_.push_back({foot[0], foot[1]});
}

hne::SpaceSpec CreatureEnvironment::observation_space() const {
  return hne::BoxSpace{
      .shape = {ObservationSize(creature_)}, .low = {}, .high = {}};
}

hne::SpaceSpec CreatureEnvironment::action_space() const {
  const int joints = creature_.joints();
  return hne::BoxSpace{.shape = {joints},
                       .low = std::vector<float>(joints, -1.0f),
                       .high = std::vector<float>(joints, 1.0f)};
}

double CreatureEnvironment::Uniform(double lo, double hi) {
  return std::uniform_real_distribution<double>(lo, hi)(random_);
}

hne::Tensor CreatureEnvironment::reset(int32_t seed) {
  if (seed >= 0) random_.seed(static_cast<uint32_t>(seed));
  const double ground = Uniform(0, 1) > kRough ? 0.0 : Uniform(0, kBumps);
  MakeGround(held_ground_.value_or(ground));
  const double yaw = Uniform(-kPi, kPi);
  const double x = Uniform(-2, 2);
  const double y = Uniform(-2, 2);
  body_.Reset(x, y, Ground(x, y), yaw);
  // Noise per joint, to vary the starting pose.
  std::normal_distribution<double> joint(0.0, 0.05);
  for (int i = 0; i < creature_.joints(); i++) {
    body_.data().qpos[7 + i] = joint(random_);
  }
  mj_forward(&body_.model(), &body_.data());
  std::ranges::fill(last_, 0.0f);
  feet_ = body_.Feet();
  steps_ = 0;
  command_ = NewCommand();
  phase_ = Uniform(0, 1);
  return Seen();
}

hne::StepResult CreatureEnvironment::step(const hne::Action& action) {
  std::vector<float> act = action.as_continuous();
  for (float& a : act) a = std::clamp(a, -1.f, 1.f);
  body_.Step(act);
  steps_++;

  const BodySense s = body_.Sense();
  const mjData& d = body_.data();
  const WalkCommand& c = command_;
  const int joints = creature_.joints();
  // Wide enough to reward a slow first step in the right direction.
  const double miss =
      (s.velocity[0] - c.forward) * (s.velocity[0] - c.forward) +
      (s.velocity[1] - c.left) * (s.velocity[1] - c.left);
  const double follow = std::exp(-miss / creature_.speed_tolerance);
  const double turn =
      std::exp(-(s.spin[2] - c.turn) * (s.spin[2] - c.turn) / 0.25);
  const double height = d.qpos[2] - Ground(d.qpos[0], d.qpos[1]);
  double twitch = 0;
  double strain = 0;
  double swing = 0;
  for (int i = 0; i < joints; i++) {
    twitch += (act[i] - last_[i]) * (act[i] - last_[i]);
    const double share = d.actuator_force[i] / creature_.strength;
    strain += share * share;
    swing += d.qvel[6 + i] * d.qvel[6 + i];
  }
  const double penalties =
      s.velocity[2] * s.velocity[2] +
      0.05 * (s.spin[0] * s.spin[0] + s.spin[1] * s.spin[1]) +
      2.0 * (s.down[0] * s.down[0] + s.down[1] * s.down[1]) + 0.02 * twitch +
      0.0045 * strain + 0.00005 * swing +
      2.0 * std::max(0.0, creature_.low_height - height);

  // A planned foot on the ground counts twice as much as a planned lift.
  const bool moving = Moving(c);
  const PerLeg<bool> down = body_.FeetDown();
  const PerLeg<std::array<double, 3>> feet = body_.Feet();
  const int legs = static_cast<int>(feet.size());
  // 2 cm for the spider, whose feet rise 3.5 cm.
  const double tolerance = creature_.swing_height / 1.75;
  const double reach = creature_.swing_height;
  double holding = 0;
  double held = 0;
  double swinging = 0;
  double lifted = 0;
  double heights = 0;
  double placed = 0;
  double slip = 0;
  for (int i = 0; i < legs; i++) {
    const PlannedFoot plan = Planned(creature_, i, phase_, moving);
    if (plan.down) {
      holding++;
      held += down[i];
    } else {
      swinging++;
      lifted += !down[i];
    }
    const double off = feet[i][2] - Ground(feet[i][0], feet[i][1]) -
                       creature_.foot_radius - plan.height;
    heights += std::exp(-off * off / (tolerance * tolerance)) / legs;
    const double misplaced = Misplaced(i, feet[i], plan.ahead);
    placed += std::exp(-misplaced * misplaced / (reach * reach)) / legs;
    if (down[i]) {
      const double vx = (feet[i][0] - feet_[i][0]) / CreatureBody::kControlStep;
      const double vy = (feet[i][1] - feet_[i][1]) / CreatureBody::kControlStep;
      slip += vx * vx + vy * vy;
    }
  }
  feet_ = feet;
  double pose = 0;
  for (int i = 0; i < joints; i++) pose += d.qpos[7 + i] * d.qpos[7 + i];
  const double gait =
      held / holding + (swinging > 0 ? 0.5 * lifted / swinging : 0.5);
  phase_ =
      std::fmod(phase_ + creature_.gait_hz * CreatureBody::kControlStep, 1.0);

  double reward = 2 * follow + creature_.turn_weight * turn +
                  kGaitWeight * (gait / 1.5 + heights + placed) -
                  (penalties + 0.5 * slip + 0.02 * pose) + 0.2;

  last_ = std::move(act);
  const bool fell = body_.Fallen(height);
  if (fell) reward -= 10;
  if (steps_ % kCommandSteps == 0) command_ = NewCommand();

  hne::StepResult r;
  r.observation = Seen();
  r.reward = static_cast<float>(reward);
  r.terminated = fell;
  const bool at_edge =
      std::max(std::abs(d.qpos[0]), std::abs(d.qpos[1])) > kGroundSize - 1;
  r.truncated = !fell && (steps_ >= kEpisodeSteps || at_edge);
  return r;
}

double CreatureEnvironment::Misplaced(int leg,
                                      const std::array<double, 3>& foot,
                                      double ahead) const {
  const mjData& d = body_.data();
  const auto [x, y] = places_[leg];
  const double seconds = ahead * (1 - creature_.swing) / creature_.gait_hz;
  double forward = -x - seconds * (command_.forward - command_.turn * y);
  double left = -y - seconds * (command_.left + command_.turn * x);
  const mjtNum* turned = d.xmat + 9;
  for (int k = 0; k < 3; k++) {
    forward += turned[3 * k] * (foot[k] - d.qpos[k]);
    left += turned[3 * k + 1] * (foot[k] - d.qpos[k]);
  }
  return std::hypot(forward, left);
}

hne::Tensor CreatureEnvironment::Seen() const {
  const mjData& d = body_.data();
  return hne::Tensor::from_flat(
      Observe(body_, last_, command_, d.qpos[2] - Ground(d.qpos[0], d.qpos[1]),
              phase_));
}

WalkCommand CreatureEnvironment::NewCommand() {
  if (held_) return *held_;
  // m/s and rad/s. A tenth of the commands is to stand still.
  if (Uniform(0, 1) < 0.1) return {};
  const WalkCommand& most = creature_.fastest;
  WalkCommand c;
  c.forward = Uniform(-creature_.fastest_back, most.forward);
  c.left = Uniform(-most.left, most.left);
  c.turn = Uniform(-most.turn, most.turn);
  const double r = Uniform(0, 1);
  if (r < 0.15) {
    c.forward = c.left = 0;
  } else if (r < 0.35) {
    c.left = c.turn = 0;
  }
  return c;
}

void CreatureEnvironment::MakeGround(double height) {
  const int n = kGroundSamples;
  std::fill(ground_.begin(), ground_.end(), 0.0);
  if (height > 0) {
    // Six products of sine waves, plus pebbles of 8x8 samples.
    for (int k = 0; k < 6; k++) {
      const double kx = Uniform(4, 18);
      const double ky = Uniform(4, 18);
      const double px = Uniform(0, 2 * kPi);
      const double py = Uniform(0, 2 * kPi);
      for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
          ground_[i * n + j] += std::sin(kx * 2 * kPi * j / n + px) *
                                std::sin(ky * 2 * kPi * i / n + py);
        }
      }
    }
    const int cells = n / 8;
    std::vector<double> pebbles(cells * cells);
    for (double& p : pebbles) p = 0.6 * Uniform(-1, 1);
    for (int i = 0; i < n; i++) {
      for (int j = 0; j < n; j++) {
        ground_[i * n + j] += pebbles[(i / 8) * cells + j / 8];
      }
    }
    const auto [lo, hi] = std::minmax_element(ground_.begin(), ground_.end());
    const double low = *lo;
    const double span = *hi - *lo + 1e-9;
    for (double& g : ground_) g = (g - low) / span;
  }
  // MuJoCo takes heights in [0, 1] and scales them by hfield_size[2].
  mjModel& m = body_.model();
  for (int i = 0; i < n * n; i++) {
    m.hfield_data[i] = static_cast<float>(ground_[i]);
  }
  m.hfield_size[2] = std::max(height, 1e-4);
  ground_height_ = height;
}

double CreatureEnvironment::Ground(double x, double y) const {
  const int n = kGroundSamples;
  const double size = kGroundSize;
  const int i =
      std::clamp(static_cast<int>((y + size) / (2 * size) * (n - 1)), 0, n - 1);
  const int j =
      std::clamp(static_cast<int>((x + size) / (2 * size) * (n - 1)), 0, n - 1);
  return ground_[i * n + j] * ground_height_;
}

}  // namespace nanommo
