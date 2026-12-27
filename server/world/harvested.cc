#include "server/world/harvested.h"

#include <chrono>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace nanommo {

void Harvested::Take(uint32_t node, std::chrono::nanoseconds back) {
  back_[node] = back;
  changes_[node] = true;
}

void Harvested::Step(std::chrono::nanoseconds clock) {
  std::erase_if(back_, [&](const auto& entry) {
    if (entry.second > clock) {
      return false;
    }
    changes_[entry.first] = false;
    return true;
  });
}

std::vector<HarvestChange> Harvested::TakeChanges() {
  std::vector<HarvestChange> changes;
  changes.reserve(changes_.size());
  for (const auto& [node, gone] : std::exchange(changes_, {})) {
    changes.push_back({.node = node, .gone = gone});
  }
  return changes;
}

}  // namespace nanommo
