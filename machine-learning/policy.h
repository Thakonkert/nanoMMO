#ifndef NANOMMO_MACHINE_LEARNING_POLICY_H_
#define NANOMMO_MACHINE_LEARNING_POLICY_H_

#include <filesystem>  // NOLINT(build/c++17)

#include "hne/core/policy_net.hpp"
#include "machine-learning/creature.h"

namespace nanommo {

struct Policy {
  const Creature* creature = nullptr;
  hne::PolicyNet net;
};

/// Reads HNE's JSON export, in which "creature" names the body. A file without
/// it is the spider's. Throws a std::exception for a file that can't be read,
/// is incomplete or doesn't fit the creature.
Policy LoadPolicy(const std::filesystem::path& path);

/// Adds the creature to an export of HNE.
void NameCreature(const std::filesystem::path& path, const Creature& creature);

}  // namespace nanommo

#endif  // NANOMMO_MACHINE_LEARNING_POLICY_H_
