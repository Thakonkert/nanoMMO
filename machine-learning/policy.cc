#include "machine-learning/policy.h"

#include <format>
#include <fstream>
#include <stdexcept>
#include <string>

#include "machine-learning/observation.h"
#include "nlohmann/json.hpp"

namespace nanommo {

Policy LoadPolicy(const std::filesystem::path& path) {
  std::ifstream file(path);
  if (!file) {
    throw std::runtime_error(std::format("can't open {}", path.string()));
  }
  const nlohmann::json json = nlohmann::json::parse(file);
  const std::string name = json.value("creature", Spider().name);
  const Creature* creature = FindCreature(name);
  if (creature == nullptr) {
    throw std::runtime_error(std::format("no creature is called {}", name));
  }
  Policy policy{.creature = creature, .net = hne::PolicyNet::from_json(json)};
  if (policy.net.obs_size() != ObservationSize(*creature) ||
      policy.net.act_size() != creature->joints()) {
    throw std::runtime_error(
        std::format("{} has {} inputs and {} outputs, and a {} has {} and {}",
                    path.string(), policy.net.obs_size(), policy.net.act_size(),
                    name, ObservationSize(*creature), creature->joints()));
  }
  return policy;
}

void NameCreature(const std::filesystem::path& path, const Creature& creature) {
  nlohmann::json json;
  std::ifstream(path) >> json;
  json["creature"] = creature.name;
  std::ofstream(path) << json;
}

}  // namespace nanommo
