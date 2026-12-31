#include "tools/bot/bout.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <random>
#include <span>
#include <vector>

#include "common/content/grip.h"
#include "common/content/skills.h"

namespace nanommo {

namespace {

// Share of the health under which a bot heals.
constexpr float kHurt = 0.6f;

bool Suits(const skills::Effect& effect, const Bout& bout) {
  if (effect.weapon()) {
    // The swing and the cuts that follow it, which the attack key brings.
    return false;
  }
  if (effect.heal() > 0) {
    return static_cast<float>(bout.health) <
           kHurt * static_cast<float>(bout.max_health);
  }
  return effect.damage() > 0 &&
         (!effect.all() || bout.Away() <= effect.reach());
}

}  // namespace

float Bout::Away() const {
  return std::hypot(foe.x - here.x, foe.z - here.z) - girth;
}

uint32_t ChooseSkill(const Content& content, std::span<const uint32_t> known,
                     const std::map<uint32_t, uint32_t>& cooldowns,
                     const Bout& bout, std::mt19937& random) {
  std::vector<uint32_t> ready;
  for (const uint32_t id : known) {
    const skills::Skill* skill = FindSkill(content.skills, id);
    if (skill != nullptr && !cooldowns.contains(id) &&
        FitsGrip(*skill, bout.grip) && Suits(skill->effect(), bout)) {
      ready.push_back(id);
    }
  }
  if (ready.empty()) {
    return 0;
  }
  return ready[std::uniform_int_distribution<std::size_t>(
      0, ready.size() - 1)(random)];
}

protocol::Input StepAround(const Bout& bout, float turn) {
  protocol::Input input;
  const float x = bout.foe.x - bout.here.x;
  const float z = bout.foe.z - bout.here.z;
  const float away = std::hypot(x, z);
  if (away <= 0.0f) {
    return input;
  }
  constexpr float kMostInward = 0.6f;
  const float inward =
      std::clamp(bout.Away() - kArmsLength, -kMostInward, kMostInward);
  const float aside = turn * std::sqrt(1.0f - inward * inward);
  input.set_x((inward * x - aside * z) / away);
  input.set_z((inward * z + aside * x) / away);
  input.set_run(true);
  return input;
}

}  // namespace nanommo
